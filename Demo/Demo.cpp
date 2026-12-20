// Demo.cpp : chat demo skeleton for HMEditor.
//
// Layout: toolbar (top) + chat output editor (middle) + chat input editor (bottom).
// Send flow: input ExportDataJson -> output InsertJsonData -> clear input -> scroll bottom.
// Enter sends, Shift+Enter inserts a newline. Auto-reply via timer + SimChatSource.
//
// Preserved from the old demo: scrollbar skin, OLE drag-drop, custom hyperlink
// object, GIF/BMP insertion, font/color selection, IME forwarding.

#include "stdafx.h"
#include "Demo.h"
#include "HMEditor.h"
#include "HMEditorGateway.h"
#include "PositionObj.h"
#include "../ScrollDecorator/HMEditorScrollable.h"
#include "../StuffObjs/StuffObjPicGif.h"
#include "../StuffObjs/StuffObjPicGdiplus.h"
#include "../StuffObjs/StuffObjTxtSeg.h"
#include "../StuffObjAttris/StuffObjAttriFont.h"
#include "../StuffObjAttris/StuffObjAttriTxtClr.h"
#include "../Common/MemFuncPack.h"
#include "../Common/FuncPack.h"
#include "../ScrollDecorator/HMSBIADefault.h"
#include "../inc/FontDepository.h"
#include "OutSideStuffObjs/StuffObjLinkAddr.h"
#include "OutSideStuffObjs/StuffObjMention.h"
#include "DropTarget.h"
#include <assert.h>
#include <gdiplus.h>
#include <io.h>
#include "tchar.h"
#include "Commdlg.h"
#include <string>
#include <vector>
#include "AtlConv.h"
#include <cstdlib>
#include <ctime>

#define MAX_LOADSTRING 100
#define CTRLID_BTN_SEND            (25800)
#define CTRLID_BTN_INSERTPIC       (25801)
#define CTRLID_BTN_INSERTGIF       (25802)
#define CTRLID_BTN_FONT            (25803)
#define CTRLID_BTN_LINK            (25804)
#define CTRLID_BTN_CLEAR           (25805)
#define CTRLID_BTN_MENTION         (25806)
#define TIMERID_AUTOREPLY          (1001)
#define INPUT_HEIGHT_DEFAULT       (80)
#define TOOLBAR_HEIGHT             (35)
#define SPLIT_GAP                  (5)

#ifndef GET_X_LPARAM
#	define GET_X_LPARAM( lParam ) (INT16)LOWORD( lParam )
#endif
#ifndef GET_Y_LPARAM
#	define GET_Y_LPARAM( lParam ) (INT16)HIWORD( lParam )
#endif

// ------------------------------------------------------------------ SimChatSource

class SimChatSource {
public:
	virtual ~SimChatSource() {}
	virtual BOOL GetNextReply( std::basic_string< TCHAR >& tstrReply, unsigned int& uDelayMs ) = 0;
};

class CSimpleSimChatSource : public SimChatSource {
public:
	CSimpleSimChatSource();
	virtual BOOL GetNextReply( std::basic_string< TCHAR >& tstrReply, unsigned int& uDelayMs );
private:
	unsigned int m_uIndex;
	static const TCHAR* s_aryReplies[];
	static const unsigned int s_uReplyCount;
};

const TCHAR* CSimpleSimChatSource::s_aryReplies[] = {
	_T("Got it!"),
	_T("That's interesting."),
	_T("Let me think about that..."),
	_T("Sure, no problem!"),
	_T("Can you elaborate on that?"),
	_T("OK, I'll check on it."),
	_T("Haha, nice one!"),
	_T("Sounds good to me."),
};
const unsigned int CSimpleSimChatSource::s_uReplyCount = 8;

CSimpleSimChatSource::CSimpleSimChatSource()
: m_uIndex( 0 ) {
}

BOOL CSimpleSimChatSource::GetNextReply( std::basic_string< TCHAR >& tstrReply, unsigned int& uDelayMs ) {
	tstrReply = s_aryReplies[ m_uIndex % s_uReplyCount ];
	m_uIndex++;
	uDelayMs = 800 + ( rand() % 1700 );
	return TRUE;
}

// ------------------------------------------------------------------ globals

CDropTarget g_dropTarget;
Gdiplus::GdiplusStartupInput m_gdiplusStartupInput;
ULONG_PTR m_gdiplusToken;
HINSTANCE hInst;
TCHAR szTitle[ MAX_LOADSTRING ];
TCHAR szWindowClass[ MAX_LOADSTRING ];
HWND hMainWnd = NULL;

HMEditorScrollable g_editorOutput;
HMEditorScrollable g_editorInput;
HMScrollBarImageAdaptorBase* g_pImageAdaptor = NULL;
SimChatSource* g_pChatSource = NULL;

unsigned int g_uFontIdUser = 0;   // my messages: black
unsigned int g_uFontIdBot = 0;    // bot messages: blue
unsigned int g_uFontIdTimestamp = 0; // timestamps: gray small

HWND hWndBtnSend = NULL;
HWND hWndBtnInsertPic = NULL;
HWND hWndBtnInsertGif = NULL;
HWND hWndBtnFont = NULL;
HWND hWndBtnLink = NULL;
HWND hWndBtnClear = NULL;
HWND hWndBtnMention = NULL;

// the mention chips found in the input by the last send (the send path
// walks the document: custom objects never travel in the JSON export)
std::vector< unsigned int > g_aryMentionIds;

// Forward declarations
ATOM MyRegisterClass( HINSTANCE hInstance );
BOOL InitInstance( HINSTANCE, int );
LRESULT CALLBACK WndProc( HWND, UINT, WPARAM, LPARAM );
INT_PTR CALLBACK About( HWND, UINT, WPARAM, LPARAM );
static void DoSend();
static void DoAutoReply();
static void ScheduleAutoReply();
static void AppendMessage( const TCHAR* szText, unsigned int uFontId, COLORREF clr, BOOL bSeparatorBefore );
static void PreseedChat();
static unsigned int CreateLinkAddrFontId();
static void OnMentionClicked( unsigned int uUserId, void* pParam );
static BOOL CollectMentionIds( const StuffObjBase* pStuffObj, void* pParam );

// the mention chips report their clicks here (CStuffObjMention::SetClickSink)
static void OnMentionClicked( unsigned int uUserId, void* pParam ) {
	TCHAR szMsg[ 128 ];

	_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("Mention chip clicked: user %u"), uUserId );
	::MessageBox( hMainWnd, szMsg, _T("HMEditor Demo"), MB_OK );
}

// EnumStuffObjs callback: the mention recipe for the send path. The chips
// travel inside the JSON now (Accept + the registered factory), so the
// walk only collects the ids for the payload metadata line. A custom
// object is recognised by its type id and read through its own accessor.
static BOOL CollectMentionIds( const StuffObjBase* pStuffObj, void* pParam ) {
	std::vector< unsigned int >* paryIds = ( std::vector< unsigned int >* )pParam;

	if ( pStuffObj->GetType() == STUFFOBJTYPE_MENTION )
		paryIds->push_back( static_cast< const CStuffObjMention* >( pStuffObj )->GetUserId() );
	return TRUE;   // keep enumerating
}

// ------------------------------------------------------------------ helpers

static void AppendMessage( const TCHAR* szText, unsigned int uFontId, COLORREF clr, BOOL bSeparatorBefore ) {
	HMEditorGateway* pGw = g_editorOutput.GetGateway();
	PosObjBase* pPosObj = NULL;
	unsigned int uCount = pGw->GetStuffObjCount();

	if ( bSeparatorBefore && ( uCount > 0 ) ) {
		CPosObjStone posEnd( uCount - 1, CPosObjStone::ESIDETYPE_RIGHT );
		pGw->InsertRawTxtData( &posEnd, uFontId, clr, _T("\r\n") );
		uCount = pGw->GetStuffObjCount();
	}
	if ( uCount == 0 ) {
		CPosObjBegin posBegin;
		pGw->InsertRawTxtData( &posBegin, uFontId, clr, szText );
	} else {
		CPosObjStone posEnd( uCount - 1, CPosObjStone::ESIDETYPE_RIGHT );
		pGw->InsertRawTxtData( &posEnd, uFontId, clr, szText );
	}
	pGw->MoveViewLines( 999999, TRUE );
	// the output editor is a display area and never holds the keyboard focus, so
	// the engine never blinks a caret in it (no host call needed); the input
	// editor keeps the keyboard (without this, typing leaks into the output)
	g_editorInput.GetGateway()->HoldKeyboardInputFocus();
}

static void DoSend() {
	HMEditorGateway* pInGw = g_editorInput.GetGateway();
	HMEditorGateway* pOutGw = g_editorOutput.GetGateway();
	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	unsigned int uSizeNeed = 0;
	unsigned int uOutCount = 0;

	if ( pInGw->GetStuffObjCount() == 0 )
		return;

	// export the input content as JSON - the mention chips travel inside it
	// (Accept override + the factory registered on the receiving editor)
	pInGw->PickAll();
	if ( !pInGw->GetPickRange( &pPosObjForward, &pPosObjBackward ) )
		return;
	if ( !pInGw->ExportDataJson( pPosObjForward, pPosObjBackward, NULL, uSizeNeed ) )
		return;
	std::vector< char > aryBuf( uSizeNeed );
	unsigned int uSizeBuf = uSizeNeed;
	if ( !pInGw->ExportDataJson( pPosObjForward, pPosObjBackward, &aryBuf[0], uSizeBuf ) )
		return;
	std::string strJson( &aryBuf[0] );

	// a newline separator before the new message
	uOutCount = pOutGw->GetStuffObjCount();
	if ( uOutCount > 0 ) {
		CPosObjStone posEnd( uOutCount - 1, CPosObjStone::ESIDETYPE_RIGHT );
		pOutGw->InsertRawTxtData( &posEnd, g_uFontIdUser, RGB(0,0,0), _T("\r\n") );
		uOutCount = pOutGw->GetStuffObjCount();
	}

	// insert the JSON content at the end
	if ( uOutCount == 0 ) {
		CPosObjBegin posBegin;
		pOutGw->InsertJsonData( &posBegin, strJson );
	} else {
		CPosObjStone posEnd( uOutCount - 1, CPosObjStone::ESIDETYPE_RIGHT );
		pOutGw->InsertJsonData( &posEnd, strJson );
	}

	// the payload metadata: the mention ids, walked from the input
	g_aryMentionIds.clear();
	pInGw->EnumStuffObjs( CollectMentionIds, &g_aryMentionIds );

	// ... shown as a grey line under the message (a real IM carries them as a
	// separate list with their text ranges)
	if ( !g_aryMentionIds.empty() ) {
		std::basic_string< TCHAR > tstrMentions( _T("[mentions:") );
		TCHAR szId[ 32 ];
		size_t i = 0;
		for ( i = 0; i < g_aryMentionIds.size(); ++i ) {
			_sntprintf_s( szId, _countof( szId ), _TRUNCATE, _T(" %u"), g_aryMentionIds[ i ] );
			tstrMentions += szId;
		}
		tstrMentions += _T("]");
		AppendMessage( tstrMentions.c_str(), g_uFontIdTimestamp, RGB( 128, 128, 128 ), TRUE );
	}

	// clear input and scroll output to bottom
	pInGw->ClearAllContent();
	pOutGw->MoveViewLines( 999999, TRUE );

	// keep typing focus on the input editor
	pInGw->HoldKeyboardInputFocus();

	ScheduleAutoReply();
}

static void ScheduleAutoReply() {
	unsigned int uDelayMs = 0;
	std::basic_string< TCHAR > tstrReply;

	if ( g_pChatSource && g_pChatSource->GetNextReply( tstrReply, uDelayMs ) ) {
		::SetTimer( hMainWnd, TIMERID_AUTOREPLY, uDelayMs, NULL );
	}
}

static void DoAutoReply() {
	unsigned int uDelayMs = 0;
	std::basic_string< TCHAR > tstrReply;

	::KillTimer( hMainWnd, TIMERID_AUTOREPLY );
	if ( !g_pChatSource || !g_pChatSource->GetNextReply( tstrReply, uDelayMs ) )
		return;
	AppendMessage( tstrReply.c_str(), g_uFontIdBot, RGB(0,100,200), TRUE );
}

static unsigned int CreateLinkAddrFontId() {
	LOGFONT lFont;
	unsigned int uFontId = 0;

	memset( &lFont, 0, sizeof(LOGFONT) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -18;
	lFont.lfUnderline = TRUE;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	uFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	return uFontId;
}

static void PreseedChat() {
	// a short pre-seeded conversation
	AppendMessage( _T("[14:30]"), g_uFontIdTimestamp, RGB(128,128,128), FALSE );
	AppendMessage( _T("Bot: Hello! Welcome to the HMEditor chat demo."), g_uFontIdBot, RGB(0,100,200), TRUE );
	AppendMessage( _T("Bot: Type in the input box below and press Enter to send."), g_uFontIdBot, RGB(0,100,200), TRUE );
	AppendMessage( _T("Me: Hi! This is a test message."), g_uFontIdUser, RGB(0,0,0), TRUE );
	AppendMessage( _T("Bot: Great! Try dragging an image into the input box."), g_uFontIdBot, RGB(0,100,200), TRUE );
	AppendMessage( _T("Me: Will do. Here's a link:"), g_uFontIdUser, RGB(0,0,0), TRUE );

	// insert a hyperlink object after the last text
	{
		HMEditorGateway* pGw = g_editorOutput.GetGateway();
		unsigned int uCount = pGw->GetStuffObjCount();
		unsigned int uFontIdLink = CreateLinkAddrFontId();
		CStuffObjLinkAddr* pLink = new CStuffObjLinkAddr( _T("www.example.com"), uFontIdLink, pGw->GetCanvas() );
		FONTDEPOSITORY_INSTANCE->ReleaseFontRef( uFontIdLink );
		if ( uCount == 0 ) {
			CPosObjBegin posBegin;
			pGw->InsertStuffObj( &posBegin, pLink );
		} else {
			CPosObjStone posEnd( uCount - 1, CPosObjStone::ESIDETYPE_RIGHT );
			pGw->InsertStuffObj( &posEnd, pLink );
		}
		pGw->MoveViewLines( 999999, TRUE );
	}
}

// ------------------------------------------------------------------ app

int APIENTRY _tWinMain( HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow ) {
	UNREFERENCED_PARAMETER( hPrevInstance );
	UNREFERENCED_PARAMETER( lpCmdLine );

	MSG msg;
	HACCEL hAccelTable;
	DWORD dwRes = OleInitialize( NULL );
	if ( dwRes != S_OK ) {
		assert( FALSE );
	}
	srand( (unsigned int)time( NULL ) );

	LoadString( hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING );
	LoadString( hInstance, IDC_DEMO, szWindowClass, MAX_LOADSTRING );
	MyRegisterClass( hInstance );

	GdiplusStartup( &m_gdiplusToken, &m_gdiplusStartupInput, NULL );

	if ( !InitInstance( hInstance, nCmdShow ) ) {
		return FALSE;
	}

	hAccelTable = LoadAccelerators( hInstance, MAKEINTRESOURCE( IDC_DEMO ) );
	while ( GetMessage( &msg, NULL, 0, 0 ) ) {
		if ( !TranslateAccelerator( msg.hwnd, hAccelTable, &msg ) ) {
			TranslateMessage( &msg );
			DispatchMessage( &msg );
		}
	}

	HMScrollBarImageAdaptorBase* pImageAdaptorOld = NULL;
	pImageAdaptorOld = g_editorOutput.SetScrollBarImageAdaptor( NULL );
	assert( pImageAdaptorOld == g_pImageAdaptor );
	pImageAdaptorOld = g_editorInput.SetScrollBarImageAdaptor( NULL );
	assert( pImageAdaptorOld == g_pImageAdaptor );
	if ( g_pImageAdaptor ) {
		delete g_pImageAdaptor;
		g_pImageAdaptor = NULL;
	}
	if ( g_pChatSource ) {
		delete g_pChatSource;
		g_pChatSource = NULL;
	}

	HMEditorShutdown();
	Gdiplus::GdiplusShutdown( m_gdiplusToken );
	OleUninitialize();

	return (int) msg.wParam;
}

ATOM MyRegisterClass( HINSTANCE hInstance ) {
	WNDCLASSEX wcex;
	wcex.cbSize = sizeof( WNDCLASSEX );
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIcon( hInstance, MAKEINTRESOURCE( IDI_DEMO ) );
	wcex.hCursor = LoadCursor( NULL, IDC_ARROW );
	wcex.hbrBackground = (HBRUSH)( COLOR_WINDOW + 1 );
	wcex.lpszMenuName = MAKEINTRESOURCE( IDC_DEMO );
	wcex.lpszClassName = szWindowClass;
	wcex.hIconSm = LoadIcon( wcex.hInstance, MAKEINTRESOURCE( IDI_SMALL ) );
	return RegisterClassEx( &wcex );
}

BOOL InitInstance( HINSTANCE hInstance, int nCmdShow ) {
	HWND hWnd;
	TCHAR szFilePath[ MAX_PATH ];
	TCHAR* pPosBackSlash = NULL;
	LOGFONT lFont;

	hInst = hInstance;
	hWnd = CreateWindow( szWindowClass, szTitle, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
		200, 200, 600, 500, NULL, NULL, hInstance, NULL );
	if ( !hWnd )
		return FALSE;
	hMainWnd = hWnd;

	// OLE drop target
	if ( !g_dropTarget.RegDropWnd( hWnd ) ) {
		assert( FALSE );
	}
	g_dropTarget.AddBinding( g_editorOutput.GetGateway() );
	g_dropTarget.AddBinding( g_editorInput.GetGateway() );

	// scrollbar skin
	if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) )
		return FALSE;
	pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
	_tcsncpy_s( pPosBackSlash + 1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\SCrollBarPic.png"), _TRUNCATE );
	g_pImageAdaptor = new HMSBIADefault( szFilePath );

	// fonts (lfQuality = ClearType: without it, memset-zero gives DEFAULT_QUALITY
	// which renders with no antialiasing on most VMs)
	memset( &lFont, 0, sizeof( LOGFONT ) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -18;
	lFont.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	g_uFontIdUser = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );

	memset( &lFont, 0, sizeof( LOGFONT ) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -18;
	lFont.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	g_uFontIdBot = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );

	memset( &lFont, 0, sizeof( LOGFONT ) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -14;
	lFont.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	g_uFontIdTimestamp = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );

	// chat source
	g_pChatSource = new CSimpleSimChatSource();

	// editors
	g_editorOutput.SetScrollBarImageAdaptor( g_pImageAdaptor );
	g_editorOutput.AttachWindow( hWnd );
	g_editorOutput.Move( 0, TOOLBAR_HEIGHT, 600, 300 );
	// the output box is a display area: read-only keeps the caret off, drops typing
	// and refuses drops (select, copy, scroll and host inserts keep working)
	g_editorOutput.GetGateway()->SetReadOnly( TRUE );

	g_editorInput.SetScrollBarImageAdaptor( g_pImageAdaptor );
	g_editorInput.AttachWindow( hWnd );
	g_editorInput.Move( 0, TOOLBAR_HEIGHT + 300, 600, INPUT_HEIGHT_DEFAULT );
	g_editorInput.GetGateway()->SetEnterNeedCtrl( FALSE );

	// toolbar buttons
	hWndBtnSend = ::CreateWindow( _T("Button"), _T("Send"), WS_CHILD | WS_VISIBLE,
		5, 5, 60, 25, hWnd, (HMENU) CTRLID_BTN_SEND, hInstance, NULL );
	hWndBtnInsertPic = ::CreateWindow( _T("Button"), _T("Pic"), WS_CHILD | WS_VISIBLE,
		70, 5, 50, 25, hWnd, (HMENU) CTRLID_BTN_INSERTPIC, hInstance, NULL );
	hWndBtnInsertGif = ::CreateWindow( _T("Button"), _T("GIF"), WS_CHILD | WS_VISIBLE,
		125, 5, 50, 25, hWnd, (HMENU) CTRLID_BTN_INSERTGIF, hInstance, NULL );
	hWndBtnFont = ::CreateWindow( _T("Button"), _T("A"), WS_CHILD | WS_VISIBLE,
		180, 5, 25, 25, hWnd, (HMENU) CTRLID_BTN_FONT, hInstance, NULL );
	hWndBtnLink = ::CreateWindow( _T("Button"), _T("L"), WS_CHILD | WS_VISIBLE,
		210, 5, 25, 25, hWnd, (HMENU) CTRLID_BTN_LINK, hInstance, NULL );
	hWndBtnClear = ::CreateWindow( _T("Button"), _T("Clear"), WS_CHILD | WS_VISIBLE,
		240, 5, 50, 25, hWnd, (HMENU) CTRLID_BTN_CLEAR, hInstance, NULL );
	hWndBtnMention = ::CreateWindow( _T("Button"), _T("@M"), WS_CHILD | WS_VISIBLE,
		295, 5, 35, 25, hWnd, (HMENU) CTRLID_BTN_MENTION, hInstance, NULL );
	CStuffObjMention::SetClickSink( OnMentionClicked, NULL );

	// the import side of the chip: the factory must be registered on every editor
	// that may receive such JSON (paste, drop, InsertJsonData)
	g_editorInput.GetGateway()->RegStuffObjCreator( "mention", CStuffObjMention::CreateMention );
	g_editorOutput.GetGateway()->RegStuffObjCreator( "mention", CStuffObjMention::CreateMention );

	// pre-seed the conversation
	PreseedChat();

	ShowWindow( hWnd, nCmdShow );
	UpdateWindow( hWnd );
	return TRUE;
}

// ------------------------------------------------------------------ WndProc

LRESULT CALLBACK WndProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	int wmId, wmEvent;
	PAINTSTRUCT ps;
	HDC hdc;
	WndMsgSinkBase* pWndMsgSink = NULL;
	BOOL bEatWndMsg = FALSE;
	LRESULT lRes;
	RECT rcClient;
	RECT rcView;
	HRGN hrgnClient;
	HRGN hrgnView;
	HBRUSH hBK;

	// Enter-to-send: intercept before forwarding to the input editor
	if ( ( message == WM_KEYDOWN ) && ( wParam == VK_RETURN ) ) {
		SHORT sShiftState = ::GetAsyncKeyState( VK_SHIFT );
		if ( !( sShiftState & 0x8000 ) ) {
			if ( g_editorInput.GetGateway()->IsFocusOwner( EFOCUSTYPE_KEYBOARD ) ) {
				DoSend();
				return 0;
			}
		}
	}

	// keyboard input messages (typing, IME) route to the keyboard focus
	// owner ONLY - a display area never receives typing
	if ( ( message == WM_CHAR ) || ( message == WM_KEYDOWN )
		|| ( message == WM_IME_STARTCOMPOSITION ) || ( message == WM_IME_COMPOSITION )
		|| ( message == WM_IME_ENDCOMPOSITION ) || ( message == WM_IME_NOTIFY )
		|| ( message == WM_IME_SETCONTEXT ) ) {
		if ( g_editorInput.GetGateway()->IsFocusOwner( EFOCUSTYPE_KEYBOARD ) ) {
			pWndMsgSink = g_editorInput.GetWndMsgSink();
			if ( pWndMsgSink ) {
				bEatWndMsg = FALSE;
				lRes = pWndMsgSink->OnWndMsg( hWnd, message, wParam, lParam, &bEatWndMsg );
				if ( bEatWndMsg )
					return lRes;
			}
		}
		// the display area as the keyboard focus owner (after a click in it): it is
		// read-only, so its sink would drop the key anyway - the host answers the two
		// keys a display area has, copy and select-all, and swallows the rest
		if ( g_editorOutput.GetGateway()->IsFocusOwner( EFOCUSTYPE_KEYBOARD ) ) {
			if ( ( message == WM_KEYDOWN ) && ( ::GetAsyncKeyState( VK_CONTROL ) & 0x8000 ) ) {
				if ( wParam == 'C' )
					g_editorOutput.GetGateway()->DoCopy();
				else if ( wParam == 'A' )
					g_editorOutput.GetGateway()->PickAll();
			}
			return 0;
		}
		return DefWindowProc( hWnd, message, wParam, lParam );
	}

	// non-keyboard messages: both editors get a chance
	// (mouse selection, scrolling, zoom, focus visuals, GIF frames)
	pWndMsgSink = g_editorOutput.GetWndMsgSink();
	if ( pWndMsgSink ) {
		switch ( message ) {
		case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN:
		case WM_MOUSEMOVE: case WM_MOUSEWHEEL:
		case WM_SETFOCUS: case WM_KILLFOCUS:
		case WM_SETCURSOR:
		case WM_HMEDITOR_DRAWGIFTRIGGER:
		case WM_HMEDITOR_PHYCARET_BLINK1FRAME:
		case WM_HMEDITOR_PHYCARET_DRAW2ORIGIN:
			bEatWndMsg = FALSE;
			lRes = pWndMsgSink->OnWndMsg( hWnd, message, wParam, lParam, &bEatWndMsg );
			if ( bEatWndMsg )
				return lRes;
			break;
		default:
			break;
		}
	}

	pWndMsgSink = g_editorInput.GetWndMsgSink();
	if ( pWndMsgSink ) {
		switch ( message ) {
		case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN:
		case WM_MOUSEMOVE: case WM_MOUSEWHEEL:
		case WM_SETFOCUS: case WM_KILLFOCUS:
		case WM_SETCURSOR:
		case WM_HMEDITOR_DRAWGIFTRIGGER:
		case WM_HMEDITOR_PHYCARET_BLINK1FRAME:
		case WM_HMEDITOR_PHYCARET_DRAW2ORIGIN:
			bEatWndMsg = FALSE;
			lRes = pWndMsgSink->OnWndMsg( hWnd, message, wParam, lParam, &bEatWndMsg );
			if ( bEatWndMsg )
				return lRes;
			break;
		default:
			break;
		}
	}

	switch ( message ) {
	case WM_TIMER:
		if ( wParam == TIMERID_AUTOREPLY ) {
			DoAutoReply();
			return 0;
		}
		break;

	case WM_COMMAND:
		wmId = LOWORD( wParam );
		wmEvent = HIWORD( wParam );
		switch ( wmId ) {
		case CTRLID_BTN_SEND:
			DoSend();
			return 0;
		case CTRLID_BTN_INSERTPIC:
			{
				TCHAR szPath[ MAX_PATH ];
				if ( ::GetModuleFileName( NULL, szPath, MAX_PATH ) ) {
					TCHAR* pSlash = _tcsrchr( szPath, _T('\\') );
					_tcscpy_s( pSlash + 1, MAX_PATH - ( pSlash + 1 - szPath ), _T("Image\\7cpt.bMp") );
					HMEditorGateway* pGw = g_editorInput.GetGateway();
					PosObjBase* pPosObj = NULL;
					if ( pGw->CreateCurCaretPosObj( &pPosObj ) ) {
						pGw->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPath ) );
						pGw->DestroyPosObj( pPosObj );
					}
					pGw->HoldKeyboardInputFocus();
					::SetFocus( hWnd );   // the button holds the Windows focus - hand it back so typing reaches the editor
				}
				return 0;
			}
		case CTRLID_BTN_INSERTGIF:
			{
				TCHAR szPath[ MAX_PATH ];
				if ( ::GetModuleFileName( NULL, szPath, MAX_PATH ) ) {
					TCHAR* pSlash = _tcsrchr( szPath, _T('\\') );
					_tcscpy_s( pSlash + 1, MAX_PATH - ( pSlash + 1 - szPath ), _T("Image\\dwa.GIF") );
					HMEditorGateway* pGw = g_editorInput.GetGateway();
					PosObjBase* pPosObj = NULL;
					if ( pGw->CreateCurCaretPosObj( &pPosObj ) ) {
						pGw->InsertStuffObj( pPosObj, new CStuffObjPicGif( szPath ) );
						pGw->DestroyPosObj( pPosObj );
					}
					pGw->HoldKeyboardInputFocus();
					::SetFocus( hWnd );   // the button holds the Windows focus - hand it back so typing reaches the editor
				}
				return 0;
			}
		case CTRLID_BTN_FONT:
			{
				HMEditorGateway* pGw = g_editorInput.GetGateway();
				const PosObjBase* pFwd = NULL;
				const PosObjBase* pBwd = NULL;
				HMEditorGateway::stuffobjattri_container_type containerAttri;
				if ( pGw->GetPickRange( &pFwd, &pBwd ) ) {
					containerAttri.push_back( new StuffObjAttriFont( g_uFontIdTimestamp ) ); // small gray
					containerAttri.push_back( new StuffObjAttriTxtClr( RGB(200, 100, 100) ) );
					pGw->SetAttributes( pFwd, pBwd, containerAttri, TRUE );
					delete containerAttri[0];
					delete containerAttri[1];
				}
				pGw->HoldKeyboardInputFocus();
				::SetFocus( hWnd );   // the button holds the Windows focus - hand it back so typing reaches the editor
				return 0;
			}
		case CTRLID_BTN_LINK:
			{
				HMEditorGateway* pGw = g_editorInput.GetGateway();
				unsigned int uFontIdLink = CreateLinkAddrFontId();
				CStuffObjLinkAddr* pLink = new CStuffObjLinkAddr( _T("www.example.com"), uFontIdLink, pGw->GetCanvas() );
				FONTDEPOSITORY_INSTANCE->ReleaseFontRef( uFontIdLink );
				PosObjBase* pPosObj = NULL;
				if ( pGw->CreateCurCaretPosObj( &pPosObj ) ) {
					pGw->InsertStuffObj( pPosObj, pLink );
					pGw->DestroyPosObj( pPosObj );
				}
				pGw->HoldKeyboardInputFocus();
				::SetFocus( hWnd );   // the button holds the Windows focus - hand it back so typing reaches the editor
				return 0;
			}
		case CTRLID_BTN_MENTION:
			{
				// the mention recipe: an atomic chip goes in at the caret. It
				// takes over one font reference (the TxtSeg convention), so add
				// one for it; if the insert does not take it, it is deleted here
				// and releases that reference in its destructor.
				static const TCHAR* s_szNames[] = { _T("zhang_san"), _T("li_si"), _T("wang_wu") };
				static unsigned int s_uNextName = 0;
				HMEditorGateway* pGw = g_editorInput.GetGateway();
				unsigned int uNameIdx = s_uNextName % 3;
				CStuffObjMention* pMention = NULL;
				PosObjBase* pPosObj = NULL;
				BOOL bInserted = FALSE;
				s_uNextName += 1;
				FONTDEPOSITORY_INSTANCE->AddFontRef( g_uFontIdUser );
				pMention = new CStuffObjMention( s_szNames[ uNameIdx ], 1001 + uNameIdx, g_uFontIdUser, pGw->GetCanvas() );
				if ( pGw->CreateCurCaretPosObj( &pPosObj ) ) {
					bInserted = pGw->InsertStuffObj( pPosObj, pMention );
					pGw->DestroyPosObj( pPosObj );
				}
				if ( !bInserted )
					delete pMention;
				pGw->HoldKeyboardInputFocus();
				::SetFocus( hWnd );   // the button holds the Windows focus - hand it back so typing reaches the editor
				return 0;
			}
		case CTRLID_BTN_CLEAR:
			g_editorOutput.GetGateway()->ClearAllContent();
			return 0;
		case IDM_ABOUT:
			DialogBox( hInst, MAKEINTRESOURCE( IDD_ABOUTBOX ), hWnd, About );
			break;
		case IDM_EXIT:
			DestroyWindow( hWnd );
			break;
		default:
			return DefWindowProc( hWnd, message, wParam, lParam );
		}
		break;

	case WM_PAINT:
		hdc = BeginPaint( hWnd, &ps );
		::GetClientRect( hWnd, &rcClient );
		g_editorOutput.GetRect( rcView );
		hrgnClient = ::CreateRectRgn( rcClient.left, rcClient.top, rcClient.right, rcClient.bottom );
		hrgnView = ::CreateRectRgn( rcView.left, rcView.top, rcView.right, rcView.bottom );
		g_editorOutput.UpdateView( hdc, ps.rcPaint );
		g_editorInput.UpdateView( hdc, ps.rcPaint );
		::SelectClipRgn( hdc, hrgnClient );
		::ExtSelectClipRgn( hdc, hrgnView, RGN_DIFF );
		hBK = ::CreateSolidBrush( RGB( 240, 240, 240 ) );
		::FillRect( hdc, &rcClient, hBK );
		::DeleteObject( hBK );
		::DeleteObject( hrgnView );
		::DeleteObject( hrgnClient );
		EndPaint( hWnd, &ps );
		break;

	case WM_ERASEBKGND:
		return 1;

	case WM_SIZE:
		{
			RECT rc;
			::GetClientRect( hWnd, &rc );
			int nW = rc.right - rc.left;
			int nH = rc.bottom - rc.top;
			int nOutH = nH - TOOLBAR_HEIGHT - SPLIT_GAP - INPUT_HEIGHT_DEFAULT;
			if ( nOutH < 50 ) nOutH = 50;
			g_editorOutput.Move( rc.left, rc.top + TOOLBAR_HEIGHT, nW, nOutH );
			g_editorInput.Move( rc.left, rc.top + TOOLBAR_HEIGHT + nOutH + SPLIT_GAP, nW, INPUT_HEIGHT_DEFAULT );
		}
		break;

	case WM_DESTROY:
		if ( !g_dropTarget.RevokeDropWnd() ) {
			assert( FALSE );
		}
		PostQuitMessage( 0 );
		break;

	default:
		return DefWindowProc( hWnd, message, wParam, lParam );
	}
	return 0;
}

INT_PTR CALLBACK About( HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam ) {
	UNREFERENCED_PARAMETER( lParam );
	switch ( message ) {
	case WM_INITDIALOG:
		return (INT_PTR) TRUE;
	case WM_COMMAND:
		if ( LOWORD( wParam ) == IDOK || LOWORD( wParam ) == IDCANCEL ) {
			EndDialog( hDlg, LOWORD( wParam ) );
			return (INT_PTR) TRUE;
		}
		break;
	}
	return (INT_PTR) FALSE;
}
