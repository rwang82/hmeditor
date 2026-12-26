// Demo.cpp : chat demo for HMEditor.
//
// Layout: toolbar (top) + chat list (middle) + input card (bottom).
//
// The chat list is the demo's OWN control (ChatList.cpp): the message display
// area is the host's job, the DLL scope is the input box (see README). The
// send flow therefore exercises the JSON exchange end to end - the input is
// exported with ExportDataJson, the host parses that JSON and renders it -
// which is exactly what an IM does with this engine.
//
// Preserved from the original demo: OLE drag-drop, the custom hyperlink
// object, the atomic @mention chip (JSON round trip + click sink), GIF/BMP
// insertion, font/colour selection, IME forwarding.

#include "stdafx.h"
#include "Demo.h"
#include "ChatList.h"
#include "HMEditor.h"
#include "HMEditorGateway.h"
#include "HMEditorCharConv.h"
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
#include "json/json.h"

#define MAX_LOADSTRING 100
#define CTRLID_BTN_SEND            (25800)
#define CTRLID_BTN_INSERTPIC       (25801)
#define CTRLID_BTN_INSERTGIF       (25802)
#define CTRLID_BTN_FONT            (25803)
#define CTRLID_BTN_LINK            (25804)
#define CTRLID_BTN_CLEAR           (25805)
#define CTRLID_BTN_MENTION         (25806)
#define TIMERID_AUTOREPLY          (1001)

// layout, raw px at 96 dpi ( scaled by Px() )
#define TOOLBAR_HEIGHT             ( 46 )
#define INPUT_CARD_HEIGHT          ( 128 )
#define INPUT_CARD_MARGIN_X        ( 14 )
#define INPUT_CARD_MARGIN_TOP      ( 8 )
#define INPUT_CARD_MARGIN_BOTTOM   ( 12 )
#define INPUT_CARD_RADIUS          ( 10 )
#define INPUT_EDITOR_INSET         ( 12 )
#define SEND_BTN_LEN               ( 38 )
#define SEND_BTN_GAP               ( 10 )
#define MIN_WINDOW_W               ( 760 )
#define MIN_WINDOW_H               ( 560 )

// chrome palette
#define CLR_WINDOW_BG              RGB( 247, 248, 249 )
#define CLR_TOOLBAR_BG             RGB( 255, 255, 255 )
#define CLR_TOOLBAR_LINE           RGB( 232, 234, 237 )
#define CLR_CARD_BORDER            RGB( 222, 225, 230 )
#define CLR_CARD_BG                RGB( 255, 255, 255 )
#define CLR_PLACEHOLDER            RGB( 165, 170, 178 )
#define CLR_SEND_BG                RGB( 7, 193, 96 )
#define CLR_SEND_BG_DIS            RGB( 200, 204, 210 )

#ifndef GET_X_LPARAM
#	define GET_X_LPARAM( lParam ) (INT16)LOWORD( lParam )
#endif
#ifndef GET_Y_LPARAM
#	define GET_Y_LPARAM( lParam ) (INT16)HIWORD( lParam )
#endif

// ------------------------------------------------------------------ dpi

static int g_nDpi = 96;

static int Px( int n ) {
	return ::MulDiv( n, g_nDpi, 96 );
}

static void InitDpi() {
	HDC hdc = ::GetDC( NULL );

	if ( hdc ) {
		int n = ::GetDeviceCaps( hdc, LOGPIXELSX );
		::ReleaseDC( NULL, hdc );
		if ( n > 0 )
			g_nDpi = n;
	}
}

// ------------------------------------------------------------------ time

static std::basic_string< TCHAR > NowTimeStr() {
	TCHAR szBuf[ 16 ];
	SYSTEMTIME st;

	::GetLocalTime( &st );
	_sntprintf_s( szBuf, _countof( szBuf ), _TRUNCATE, _T("%02u:%02u"), st.wHour, st.wMinute );
	return std::basic_string< TCHAR >( szBuf );
}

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
	_T("Got it, thanks!"),
	_T("That's interesting."),
	_T("Let me think about that..."),
	_T("Sure, no problem."),
	_T("Can you elaborate?"),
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
	uDelayMs = 900 + ( rand() % 1400 );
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

HMEditorScrollable g_editorInput;
CChatList g_chatList;
HMScrollBarImageAdaptorBase* g_pImageAdaptor = NULL;
SimChatSource* g_pChatSource = NULL;

unsigned int g_uFontIdUser = 0;      // my messages: black
unsigned int g_uFontIdBot = 0;       // bot messages: blue
unsigned int g_uFontIdTimestamp = 0; // timestamps: gray small

HWND hWndBtnInsertPic = NULL;
HWND hWndBtnInsertGif = NULL;
HWND hWndBtnFont = NULL;
HWND hWndBtnLink = NULL;
HWND hWndBtnClear = NULL;
HWND hWndBtnMention = NULL;

BOOL g_bSendHot = FALSE;             // the mouse is over the send button

// the mention chips found in the input by the last send ( the send path walks
// the document: custom objects never travel in the plain text )
std::vector< unsigned int > g_aryMentionIds;

// Forward declarations
ATOM MyRegisterClass( HINSTANCE hInstance );
BOOL InitInstance( HINSTANCE, int );
LRESULT CALLBACK WndProc( HWND, UINT, WPARAM, LPARAM );
INT_PTR CALLBACK About( HWND, UINT, WPARAM, LPARAM );
static void DoSend();
static void DoAutoReply();
static void ScheduleAutoReply();
static void PreseedChat();
static unsigned int CreateLinkAddrFontId();
static void OnMentionClicked( unsigned int uUserId, void* pParam );
static BOOL CollectMentionIds( const StuffObjBase* pStuffObj, void* pParam );
static RECT GetInputCardRect();
static RECT GetSendBtnRect();
static BOOL IsInputEmpty();
static std::basic_string< TCHAR > ExeDirFile( const TCHAR* szName );
static void OnCaretObjChanging( const PosObjBase* pOld, const PosObjBase* pNew, void* pParam );

// the mention chips report their clicks here (CStuffObjMention::SetClickSink)
static void OnMentionClicked( unsigned int uUserId, void* pParam ) {
	TCHAR szMsg[ 128 ];

	_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("Mention chip clicked: user %u"), uUserId );
	::MessageBox( hMainWnd, szMsg, _T("HMEditor Demo"), MB_OK );
}

// EnumStuffObjs callback: collect the mention ids for the payload metadata line.
static BOOL CollectMentionIds( const StuffObjBase* pStuffObj, void* pParam ) {
	std::vector< unsigned int >* paryIds = ( std::vector< unsigned int >* )pParam;

	if ( pStuffObj->GetType() == STUFFOBJTYPE_MENTION )
		paryIds->push_back( static_cast< const CStuffObjMention* >( pStuffObj )->GetUserId() );
	return TRUE;   // keep enumerating
}

// ------------------------------------------------------------------ geometry

static RECT GetInputCardRect() {
	RECT rc;

	::GetClientRect( hMainWnd, &rc );
	rc.left += Px( INPUT_CARD_MARGIN_X );
	rc.right -= Px( INPUT_CARD_MARGIN_X );
	rc.top = rc.bottom - Px( INPUT_CARD_MARGIN_BOTTOM + INPUT_CARD_HEIGHT );
	rc.bottom = rc.bottom - Px( INPUT_CARD_MARGIN_BOTTOM );
	return rc;
}

static RECT GetChatRect() {
	RECT rc;

	::GetClientRect( hMainWnd, &rc );
	rc.top += Px( TOOLBAR_HEIGHT );
	rc.bottom -= Px( INPUT_CARD_MARGIN_TOP + INPUT_CARD_HEIGHT + INPUT_CARD_MARGIN_BOTTOM );
	return rc;
}

static RECT GetSendBtnRect() {
	RECT rcCard = GetInputCardRect();
	RECT rc;

	rc.left = rcCard.right - Px( INPUT_EDITOR_INSET + SEND_BTN_LEN );
	rc.right = rc.left + Px( SEND_BTN_LEN );
	rc.top = rcCard.top + ( ( rcCard.bottom - rcCard.top ) - Px( SEND_BTN_LEN ) ) / 2;
	rc.bottom = rc.top + Px( SEND_BTN_LEN );
	return rc;
}

static BOOL IsInputEmpty() {
	return ( g_editorInput.GetGateway()->GetStuffObjCount() == 0 );
}

// Absolute path of a file shipped next to the exe, the demo's pictures.
// A relative path would break as soon as the cwd is not the exe directory.
static std::basic_string< TCHAR > ExeDirFile( const TCHAR* szName ) {
	TCHAR szPath[ MAX_PATH ];
	TCHAR* pSlash = NULL;

	if ( !::GetModuleFileName( NULL, szPath, MAX_PATH ) )
		return std::basic_string< TCHAR >();
	pSlash = _tcsrchr( szPath, _T('\\') );
	if ( !pSlash )
		return std::basic_string< TCHAR >();
	_tcscpy_s( pSlash + 1, _countof( szPath ) - ( pSlash + 1 - szPath ), szName );
	return std::basic_string< TCHAR >( szPath );
}

// The engine reports every caret-object change, and that is exactly where the
// input flips between empty and non-empty: first char, last delete, clear,
// paste into an empty box. The send button colour and the placeholder follow
// that flip, so the input card is invalidated and re-read on the next paint.
// The callback runs while the document is still changing, hence the deferred
// re-read instead of a decision made here.
static void OnCaretObjChanging( const PosObjBase* pOld, const PosObjBase* pNew, void* pParam ) {
	UNREFERENCED_PARAMETER( pOld );
	UNREFERENCED_PARAMETER( pNew );
	UNREFERENCED_PARAMETER( pParam );
	RECT rcCard = GetInputCardRect();
	::InvalidateRect( hMainWnd, &rcCard, FALSE );
}

// ------------------------------------------------------------------ json -> message

// the send path: the input is exported with ExportDataJson and the HOST parses
// it, exactly the way an IM renders a message it just sent. The JSON is the
// exchange format (doc/HMEditorAPI.md 5), not an internal detail.
struct SMessageParts {
	std::basic_string< TCHAR > strText;
	std::vector< std::basic_string< TCHAR > > aryImages;   // block-level, in order
};

static BOOL ParseMessageJson( const std::string& strJson, SMessageParts& parts ) {
	Json::Value valRoot;
	Json::Reader reader;

	if ( !reader.parse( strJson, valRoot ) )
		return FALSE;
	const Json::Value& valDatas = valRoot[ "datas" ];
	if ( !valDatas.isArray() )
		return FALSE;

	for ( unsigned int i = 0; i < valDatas.size(); ++i ) {
		const Json::Value& valItem = valDatas[ i ];
		std::string strType = valItem[ "type" ].isString() ? valItem[ "type" ].asString() : "";
		const Json::Value& valData = valItem[ "data" ];
		if ( strType == "mention" ) {
			CHMUTF82T conv( valData[ "nickname" ].asString().c_str() );
			parts.strText += _T("@");
			parts.strText += conv.GetValue();
			continue;
		}
		if ( strType == "image" ) {
			CHMUTF82T conv( valData[ "filepath" ].asString().c_str() );
			parts.aryImages.push_back( std::basic_string< TCHAR >( conv.GetValue() ) );
			continue;
		}
		// "string" and the link object ( a TxtSeg subclass ) both carry plain text
		if ( valData[ "string" ].isString() ) {
			CHMUTF82T conv( valData[ "string" ].asString().c_str() );
			parts.strText += conv.GetValue();
		}
	}
	return TRUE;
}

// ------------------------------------------------------------------ send

static void DoSend() {
	HMEditorGateway* pInGw = g_editorInput.GetGateway();
	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	unsigned int uSizeNeed = 0;

	if ( pInGw->GetStuffObjCount() == 0 )
		return;

	pInGw->PickAll();
	if ( !pInGw->GetPickRange( &pPosObjForward, &pPosObjBackward ) )
		return;
	if ( !pInGw->ExportDataJson( pPosObjForward, pPosObjBackward, NULL, uSizeNeed ) )
		return;
	std::vector< char > aryBuf( uSizeNeed );
	unsigned int uSizeBuf = uSizeNeed;
	if ( !pInGw->ExportDataJson( pPosObjForward, pPosObjBackward, &aryBuf[ 0 ], uSizeBuf ) )
		return;
	std::string strJson( &aryBuf[ 0 ], uSizeBuf );

	// the host renders the message it just produced
	SMessageParts parts;
	if ( !ParseMessageJson( strJson, parts ) )
		return;

	std::basic_string< TCHAR > strTime = NowTimeStr();
	if ( !parts.strText.empty() )
		g_chatList.AppendText( CChatList::SENDER_SELF, _T("Me"), strTime.c_str(), parts.strText.c_str() );
	for ( size_t i = 0; i < parts.aryImages.size(); ++i )
		g_chatList.AppendImage( CChatList::SENDER_SELF, _T("Me"), strTime.c_str(), parts.aryImages[ i ].c_str() );

	// the payload metadata: the mention ids, walked from the input
	g_aryMentionIds.clear();
	pInGw->EnumStuffObjs( CollectMentionIds, &g_aryMentionIds );
	if ( !g_aryMentionIds.empty() ) {
		std::basic_string< TCHAR > tstrMentions( _T("[mentions:") );
		TCHAR szId[ 32 ];
		for ( size_t i = 0; i < g_aryMentionIds.size(); ++i ) {
			_sntprintf_s( szId, _countof( szId ), _TRUNCATE, _T(" %u"), g_aryMentionIds[ i ] );
			tstrMentions += szId;
		}
		tstrMentions += _T("]");
		g_chatList.AppendText( CChatList::SENDER_SYSTEM, NULL, NULL, tstrMentions.c_str() );
	}

	// clear the input, keep the keyboard there, scroll to the new message
	pInGw->ClearAllContent();
	pInGw->HoldKeyboardInputFocus();
	g_chatList.ScrollToBottom();
	::InvalidateRect( hMainWnd, NULL, FALSE );

	ScheduleAutoReply();
}

static void ScheduleAutoReply() {
	unsigned int uDelayMs = 0;
	std::basic_string< TCHAR > tstrReply;

	if ( g_pChatSource && g_pChatSource->GetNextReply( tstrReply, uDelayMs ) )
		::SetTimer( hMainWnd, TIMERID_AUTOREPLY, uDelayMs, NULL );
}

static void DoAutoReply() {
	unsigned int uDelayMs = 0;
	std::basic_string< TCHAR > tstrReply;

	::KillTimer( hMainWnd, TIMERID_AUTOREPLY );
	if ( !g_pChatSource || !g_pChatSource->GetNextReply( tstrReply, uDelayMs ) )
		return;
	std::basic_string< TCHAR > strTime = NowTimeStr();
	g_chatList.AppendText( CChatList::SENDER_PEER, _T("Bot"), strTime.c_str(), tstrReply.c_str() );
}

static unsigned int CreateLinkAddrFontId() {
	LOGFONT lFont;
	unsigned int uFontId = 0;

	memset( &lFont, 0, sizeof(LOGFONT) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -Px( 18 );
	lFont.lfUnderline = TRUE;
	lFont.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	uFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	return uFontId;
}

static void PreseedChat() {
	std::basic_string< TCHAR > strTime = NowTimeStr();

	// a short pre-seeded conversation, the way a real transcript reads
	g_chatList.AppendText( CChatList::SENDER_PEER, _T("Bot"), _T("14:30"),
		_T("Hi! This is the HMEditor chat input demo. Type below and press Enter.") );
	g_chatList.AppendText( CChatList::SENDER_SELF, _T("Me"), _T("14:31"),
		_T("Looks good. Let me try a long message so the bubble wraps at word boundaries and grows to fit.") );
	g_chatList.AppendText( CChatList::SENDER_PEER, _T("Bot"), _T("14:31"),
		_T("Nice. Try the toolbar: insert a picture or a GIF, add a link, or drop an @mention chip.") );
	g_chatList.AppendImage( CChatList::SENDER_PEER, _T("Bot"), _T("14:32"),
		ExeDirFile( _T("Image\\_7cpt.bmp") ).c_str() );
	g_chatList.AppendText( CChatList::SENDER_PEER, _T("Bot"), _T("14:32"),
		_T("That one went in as a block image. Inline pictures stay in the text flow.") );
	g_chatList.ScrollToBottom();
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
	InitDpi();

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
	// CS_HREDRAW/VREDRAW off: the engine and the chat list repaint their own bands
	wcex.style = CS_DBLCLKS;
	wcex.lpfnWndProc = WndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIcon( hInstance, MAKEINTRESOURCE( IDI_DEMO ) );
	wcex.hCursor = LoadCursor( NULL, IDC_ARROW );
	wcex.hbrBackground = NULL;
	wcex.lpszMenuName = NULL;   // no menu bar: the toolbar is the whole chrome
	wcex.lpszClassName = szWindowClass;
	wcex.hIconSm = LoadIcon( wcex.hInstance, MAKEINTRESOURCE( IDI_SMALL ) );
	return RegisterClassEx( &wcex );
}

BOOL InitInstance( HINSTANCE hInstance, int nCmdShow ) {
	HWND hWnd;
	TCHAR szFilePath[ MAX_PATH ];
	TCHAR* pPosBackSlash = NULL;
	LOGFONT lFont;
	int nW = Px( 1000 );
	int nH = Px( 700 );

	hInst = hInstance;
	hWnd = CreateWindow( szWindowClass, szTitle, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
		CW_USEDEFAULT, CW_USEDEFAULT, nW, nH, NULL, NULL, hInstance, NULL );
	if ( !hWnd )
		return FALSE;
	hMainWnd = hWnd;

	// OLE drop target: the input editor accepts drops, the transcript does not
	if ( !g_dropTarget.RegDropWnd( hWnd ) ) {
		assert( FALSE );
	}
	g_dropTarget.AddBinding( g_editorInput.GetGateway() );

	// scrollbar skin ( the input editor's own scrollbar )
	if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) )
		return FALSE;
	pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
	_tcsncpy_s( pPosBackSlash + 1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\SCrollBarPic.png"), _TRUNCATE );
	g_pImageAdaptor = new HMSBIADefault( szFilePath );

	// fonts ( lfQuality = ClearType: without it, memset-zero gives
	// DEFAULT_QUALITY which renders with no antialiasing on most VMs )
	memset( &lFont, 0, sizeof( LOGFONT ) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -Px( 18 );
	lFont.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	g_uFontIdUser = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );

	memset( &lFont, 0, sizeof( LOGFONT ) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -Px( 18 );
	lFont.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	g_uFontIdBot = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );

	memset( &lFont, 0, sizeof( LOGFONT ) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -Px( 14 );
	lFont.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	g_uFontIdTimestamp = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );

	// chat source
	g_pChatSource = new CSimpleSimChatSource();

	// the input editor: the product. Everything else on this window is host code.
	g_editorInput.SetScrollBarImageAdaptor( g_pImageAdaptor );
	g_editorInput.AttachWindow( hWnd );
	g_editorInput.GetGateway()->SetEnterNeedCtrl( FALSE );
	// the input card follows the empty / non-empty flip of the editor
	g_editorInput.GetGateway()->RegCOCCItem( OnCaretObjChanging, NULL );

	// the chat list: the host's own control
	g_chatList.SetDpi( g_nDpi );
	g_chatList.Attach( hWnd );

	// toolbar buttons
	hWndBtnInsertPic = ::CreateWindow( _T("Button"), _T("Image"), WS_CHILD | WS_VISIBLE,
		Px( 12 ), Px( 11 ), Px( 62 ), Px( 24 ), hWnd, (HMENU) CTRLID_BTN_INSERTPIC, hInstance, NULL );
	hWndBtnInsertGif = ::CreateWindow( _T("Button"), _T("GIF"), WS_CHILD | WS_VISIBLE,
		Px( 80 ), Px( 11 ), Px( 50 ), Px( 24 ), hWnd, (HMENU) CTRLID_BTN_INSERTGIF, hInstance, NULL );
	hWndBtnFont = ::CreateWindow( _T("Button"), _T("A"), WS_CHILD | WS_VISIBLE,
		Px( 136 ), Px( 11 ), Px( 30 ), Px( 24 ), hWnd, (HMENU) CTRLID_BTN_FONT, hInstance, NULL );
	hWndBtnLink = ::CreateWindow( _T("Button"), _T("Link"), WS_CHILD | WS_VISIBLE,
		Px( 172 ), Px( 11 ), Px( 48 ), Px( 24 ), hWnd, (HMENU) CTRLID_BTN_LINK, hInstance, NULL );
	hWndBtnMention = ::CreateWindow( _T("Button"), _T("@"), WS_CHILD | WS_VISIBLE,
		Px( 226 ), Px( 11 ), Px( 30 ), Px( 24 ), hWnd, (HMENU) CTRLID_BTN_MENTION, hInstance, NULL );
	hWndBtnClear = ::CreateWindow( _T("Button"), _T("Clear"), WS_CHILD | WS_VISIBLE,
		Px( 262 ), Px( 11 ), Px( 52 ), Px( 24 ), hWnd, (HMENU) CTRLID_BTN_CLEAR, hInstance, NULL );
	CStuffObjMention::SetClickSink( OnMentionClicked, NULL );

	// the import side of the chip: the factory must be registered on every editor
	// that may receive such JSON ( paste, drop, InsertJsonData )
	g_editorInput.GetGateway()->RegStuffObjCreator( "mention", CStuffObjMention::CreateMention );

	PreseedChat();

	// first layout
	{
		RECT rc;
		::GetClientRect( hWnd, &rc );
		RECT rcChat = GetChatRect();
		RECT rcCard = GetInputCardRect();
		g_chatList.Move( rcChat.left, rcChat.top, rcChat.right - rcChat.left, rcChat.bottom - rcChat.top );
		g_editorInput.Move( rcCard.left + Px( INPUT_EDITOR_INSET ), rcCard.top + Px( INPUT_EDITOR_INSET ),
			( rcCard.right - rcCard.left ) - Px( 2 * INPUT_EDITOR_INSET + SEND_BTN_LEN + SEND_BTN_GAP ),
			( rcCard.bottom - rcCard.top ) - Px( 2 * INPUT_EDITOR_INSET ) );
	}

	ShowWindow( hWnd, nCmdShow );
	UpdateWindow( hWnd );
	g_editorInput.GetGateway()->HoldKeyboardInputFocus();
	return TRUE;
}

// ------------------------------------------------------------------ WndProc

// the window surface, under everything
static void PaintBackground( HDC hdc ) {
	RECT rcClient;
	HBRUSH hBrushBg;

	::GetClientRect( hMainWnd, &rcClient );
	hBrushBg = ::CreateSolidBrush( CLR_WINDOW_BG );
	::FillRect( hdc, &rcClient, hBrushBg );
	::DeleteObject( hBrushBg );
}

// the toolbar band and the input card. Painted AFTER the transcript: the
// transcript is clipped to its own rect, and should it ever bleed, the chrome
// still ends up on top.
static void PaintChrome( HDC hdc ) {
	RECT rcClient;
	RECT rcCard = GetInputCardRect();

	::GetClientRect( hMainWnd, &rcClient );

	// toolbar band + hairline
	{
		RECT rcBar = rcClient;
		rcBar.bottom = rcClient.top + Px( TOOLBAR_HEIGHT );
		HBRUSH hBrushBar = ::CreateSolidBrush( CLR_TOOLBAR_BG );
		::FillRect( hdc, &rcBar, hBrushBar );
		::DeleteObject( hBrushBar );
		RECT rcLine = rcBar;
		rcLine.top = rcLine.bottom - 1;
		HBRUSH hBrushLine = ::CreateSolidBrush( CLR_TOOLBAR_LINE );
		::FillRect( hdc, &rcLine, hBrushLine );
		::DeleteObject( hBrushLine );
	}

	// input card: a rounded white card with a hairline border
	{
		Gdiplus::Graphics g( hdc );
		g.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
		g.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );
		Gdiplus::GraphicsPath path;
		int nD = Px( 2 * INPUT_CARD_RADIUS );
		path.AddArc( rcCard.left, rcCard.top, nD, nD, 180, 90 );
		path.AddArc( rcCard.right - nD, rcCard.top, nD, nD, 270, 90 );
		path.AddArc( rcCard.right - nD, rcCard.bottom - nD, nD, nD, 0, 90 );
		path.AddArc( rcCard.left, rcCard.bottom - nD, nD, nD, 90, 90 );
		path.CloseFigure();
		Gdiplus::Color clrFill( GetRValue( CLR_CARD_BG ), GetGValue( CLR_CARD_BG ), GetBValue( CLR_CARD_BG ) );
		Gdiplus::SolidBrush brushFill( clrFill );
		g.FillPath( &brushFill, &path );
		Gdiplus::Color clrLine( GetRValue( CLR_CARD_BORDER ), GetGValue( CLR_CARD_BORDER ), GetBValue( CLR_CARD_BORDER ) );
		Gdiplus::Pen pen( clrLine, 1.0f );
		g.DrawPath( &pen, &path );
	}
}

static void PaintSendButton( HDC hdc ) {
	RECT rc = GetSendBtnRect();
	Gdiplus::Graphics g( hdc );
	g.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
	g.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );

	BOOL bEnabled = !IsInputEmpty();
	COLORREF clr = bEnabled ? ( g_bSendHot ? RGB( 6, 174, 86 ) : CLR_SEND_BG ) : CLR_SEND_BG_DIS;
	Gdiplus::Color clrFill( GetRValue( clr ), GetGValue( clr ), GetBValue( clr ) );
	Gdiplus::SolidBrush brush( clrFill );
	g.FillEllipse( &brush, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top );

	// a white paper-plane-ish arrow
	int nCx = ( rc.left + rc.right ) / 2;
	int nCy = ( rc.top + rc.bottom ) / 2;
	Gdiplus::Point aryPts[ 3 ];
	aryPts[ 0 ] = Gdiplus::Point( nCx - Px( 6 ), nCy - Px( 7 ) );
	aryPts[ 1 ] = Gdiplus::Point( nCx + Px( 8 ), nCy );
	aryPts[ 2 ] = Gdiplus::Point( nCx - Px( 6 ), nCy + Px( 7 ) );
	Gdiplus::SolidBrush brushArrow( Gdiplus::Color( 255, 255, 255 ) );
	g.FillPolygon( &brushArrow, aryPts, 3, Gdiplus::FillModeAlternate );
}

static void PaintPlaceholder( HDC hdc ) {
	if ( !IsInputEmpty() )
		return;

	RECT rcCard = GetInputCardRect();
	RECT rc = rcCard;
	rc.left += Px( INPUT_EDITOR_INSET ) + Px( 2 );
	rc.top += Px( INPUT_EDITOR_INSET );
	rc.right -= Px( 2 * INPUT_EDITOR_INSET + SEND_BTN_LEN + SEND_BTN_GAP );
	rc.bottom -= Px( INPUT_EDITOR_INSET );

	LOGFONT lf;
	memset( &lf, 0, sizeof( LOGFONT ) );
	lf.lfCharSet = DEFAULT_CHARSET;
	lf.lfHeight = -Px( 18 );
	lf.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lf.lfFaceName, _T("Microsoft YaHei") );
	HFONT hFont = ::CreateFontIndirect( &lf );
	HGDIOBJ hOld = ::SelectObject( hdc, hFont );
	::SetBkMode( hdc, TRANSPARENT );
	::SetTextColor( hdc, CLR_PLACEHOLDER );
	::DrawText( hdc, _T("Type a message..."), -1, &rc, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX );
	::SelectObject( hdc, hOld );
	::DeleteObject( hFont );
}

static void Layout() {
	RECT rcChat = GetChatRect();
	RECT rcCard = GetInputCardRect();

	g_chatList.Move( rcChat.left, rcChat.top, rcChat.right - rcChat.left, rcChat.bottom - rcChat.top );
	g_editorInput.Move( rcCard.left + Px( INPUT_EDITOR_INSET ), rcCard.top + Px( INPUT_EDITOR_INSET ),
		( rcCard.right - rcCard.left ) - Px( 2 * INPUT_EDITOR_INSET + SEND_BTN_LEN + SEND_BTN_GAP ),
		( rcCard.bottom - rcCard.top ) - Px( 2 * INPUT_EDITOR_INSET ) );
}

LRESULT CALLBACK WndProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	int wmId, wmEvent;
	PAINTSTRUCT ps;
	HDC hdc;
	WndMsgSinkBase* pWndMsgSink = NULL;
	BOOL bEatWndMsg = FALSE;
	LRESULT lRes;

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

	// keyboard input messages ( typing, IME ) route to the keyboard focus owner ONLY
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
		return DefWindowProc( hWnd, message, wParam, lParam );
	}

	// the send button owns its hover state; this must run before the editor sink
	// gets a chance to eat WM_SETCURSOR
	if ( message == WM_SETCURSOR ) {
		POINT pt;
		::GetCursorPos( &pt );
		::ScreenToClient( hWnd, &pt );
		RECT rcSend = GetSendBtnRect();
		BOOL bHot = ::PtInRect( &rcSend, pt );
		if ( bHot != g_bSendHot ) {
			g_bSendHot = bHot;
			::InvalidateRect( hWnd, &rcSend, FALSE );
		}
		if ( bHot ) {
			::SetCursor( ::LoadCursor( NULL, IDC_HAND ) );
			return TRUE;
		}
	}

	// the chat list eats the wheel while the cursor is over the transcript
	if ( message == WM_MOUSEWHEEL ) {
		POINT pt = { GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) };
		::ScreenToClient( hWnd, &pt );
		if ( g_chatList.OnMouseWheel( (int)(short)HIWORD( wParam ), pt ) )
			return 0;
	}

	// non-keyboard messages: the input editor gets its chance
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

	case WM_LBUTTONDOWN:
		{
			POINT pt = { GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) };
			RECT rcSend = GetSendBtnRect();
			if ( ::PtInRect( &rcSend, pt ) ) {
				DoSend();
				return 0;
			}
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
					// a real photo: the old reg_pic_big.bmp fixture is solid black
					// and read as a rendering bug in every screenshot
					_tcscpy_s( pSlash + 1, MAX_PATH - ( pSlash + 1 - szPath ), _T("Image\\_7cpt.bmp") );
					HMEditorGateway* pGw = g_editorInput.GetGateway();
					PosObjBase* pPosObj = NULL;
					if ( pGw->CreateCurCaretPosObj( &pPosObj ) ) {
						pGw->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPath ) );
						pGw->DestroyPosObj( pPosObj );
					}
					pGw->HoldKeyboardInputFocus();
					::SetFocus( hWnd );
				}
				return 0;
			}
		case CTRLID_BTN_INSERTGIF:
			{
				TCHAR szPath[ MAX_PATH ];
				if ( ::GetModuleFileName( NULL, szPath, MAX_PATH ) ) {
					TCHAR* pSlash = _tcsrchr( szPath, _T('\\') );
					_tcscpy_s( pSlash + 1, MAX_PATH - ( pSlash + 1 - szPath ), _T("Image\\baiqiu.gIf") );
					HMEditorGateway* pGw = g_editorInput.GetGateway();
					PosObjBase* pPosObj = NULL;
					if ( pGw->CreateCurCaretPosObj( &pPosObj ) ) {
						pGw->InsertStuffObj( pPosObj, new CStuffObjPicGif( szPath ) );
						pGw->DestroyPosObj( pPosObj );
					}
					pGw->HoldKeyboardInputFocus();
					::SetFocus( hWnd );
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
					containerAttri.push_back( new StuffObjAttriFont( g_uFontIdTimestamp ) );
					containerAttri.push_back( new StuffObjAttriTxtClr( RGB(200, 100, 100) ) );
					pGw->SetAttributes( pFwd, pBwd, containerAttri, TRUE );
					delete containerAttri[0];
					delete containerAttri[1];
				}
				pGw->HoldKeyboardInputFocus();
				::SetFocus( hWnd );
				return 0;
			}
		case CTRLID_BTN_LINK:
			{
				HMEditorGateway* pGw = g_editorInput.GetGateway();
				unsigned int uFontIdLink = CreateLinkAddrFontId();
				CStuffObjLinkAddr* pLink = new CStuffObjLinkAddr( _T("example.com"), uFontIdLink, pGw->GetCanvas() );
				FONTDEPOSITORY_INSTANCE->ReleaseFontRef( uFontIdLink );
				PosObjBase* pPosObj = NULL;
				if ( pGw->CreateCurCaretPosObj( &pPosObj ) ) {
					pGw->InsertStuffObj( pPosObj, pLink );
					pGw->DestroyPosObj( pPosObj );
				}
				pGw->HoldKeyboardInputFocus();
				::SetFocus( hWnd );
				return 0;
			}
		case CTRLID_BTN_MENTION:
			{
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
				::SetFocus( hWnd );
				return 0;
			}
		case CTRLID_BTN_CLEAR:
			g_chatList.Clear();
			::InvalidateRect( hWnd, NULL, FALSE );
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
		PaintBackground( hdc );
		g_chatList.OnPaint( hdc, ps.rcPaint );
		PaintChrome( hdc );
		g_editorInput.UpdateView( hdc, ps.rcPaint );
		PaintPlaceholder( hdc );
		PaintSendButton( hdc );
		EndPaint( hWnd, &ps );
		break;

	case WM_ERASEBKGND:
		return 1;

	case WM_SETFOCUS:
		g_editorInput.GetGateway()->HoldKeyboardInputFocus();
		break;

	case WM_SIZE:
		if ( wParam != SIZE_MINIMIZED ) {
			Layout();
			::InvalidateRect( hWnd, NULL, FALSE );
		}
		break;

	case WM_GETMINMAXINFO:
		{
			LPMINMAXINFO pMMI = (LPMINMAXINFO)lParam;
			pMMI->ptMinTrackSize.x = Px( MIN_WINDOW_W );
			pMMI->ptMinTrackSize.y = Px( MIN_WINDOW_H );
		}
		break;

	case WM_DESTROY:
		::KillTimer( hWnd, TIMERID_AUTOREPLY );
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
