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
#include <CommCtrl.h>
#pragma comment( lib, "comctl32.lib" )   // tooltips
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
#define TIMERID_AUTOGROW           (1002)

// layout, raw px at 96 dpi ( scaled by Px() )
#define TOOLBAR_HEIGHT             ( 46 )
#define TOOLBAR_BTN_W              ( 36 )
#define TOOLBAR_BTN_H              ( 30 )
#define TOOLBAR_BTN_GAP            ( 6 )
#define TOOLBAR_BTN_X0             ( 12 )
#define TOOLBAR_BTN_Y              ( 8 )
#define INPUT_CARD_MARGIN_X        ( 14 )
#define INPUT_CARD_MARGIN_TOP      ( 8 )
#define INPUT_CARD_MARGIN_BOTTOM   ( 12 )
#define INPUT_CARD_RADIUS          ( 10 )
#define INPUT_EDITOR_INSET         ( 12 )
#define INPUT_CARD_MIN_H           ( 96 )    // ~3 lines
#define INPUT_CARD_MAX_H           ( 240 )   // then the editor scrolls inside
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
#define CLR_TOOLBTN_HOVER          RGB( 238, 240, 243 )
#define CLR_TOOLBTN_PUSH           RGB( 228, 231, 235 )
#define CLR_TOOLBTN_GLYPH          RGB( 70, 74, 80 )
#define CLR_TOOLBTN_GLYPH_HOT      RGB( 24, 27, 31 )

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

BOOL g_bSendHot = FALSE;             // the mouse is over the send button
int g_nCardH = 0;                    // input card height in client px, follows the content
BOOL g_bInputEmpty = TRUE;           // the empty state the card was last painted for
// diagnostics: HMEDITOR_DEMO_PAINT_COUNT=1 puts the host WM_PAINT count in the
// title bar, so a screenshot can show what does and does not repaint the host
BOOL g_bCountPaints = FALSE;
unsigned int g_uPaintCount = 0;

// off-screen composition buffer for WM_PAINT: everything is drawn here, then
// copied to the screen in one BitBlt, so no intermediate state is ever seen
static HDC g_hdcPaintBuf = NULL;
static HBITMAP g_hbmPaintBuf = NULL;
static HGDIOBJ g_hbmPaintBufOld = NULL;
static int g_nPaintBufW = 0;
static int g_nPaintBufH = 0;

// the mention chips found in the input by the last send ( the send path walks
// the document: custom objects never travel in the plain text )
std::vector< unsigned int > g_aryMentionIds;

// Forward declarations
ATOM MyRegisterClass( HINSTANCE hInstance );
BOOL InitInstance( HINSTANCE, int );
LRESULT CALLBACK WndProc( HWND, UINT, WPARAM, LPARAM );
static void DoSend();
static void DoAutoReply();
static void ScheduleAutoReply();
static void PreseedChat();
static unsigned int CreateLinkAddrFontId();
static void OnMentionClicked( unsigned int uUserId, void* pParam );
static BOOL CollectMentionIds( const StuffObjBase* pStuffObj, void* pParam );
static RECT GetInputCardRect();
static RECT GetChatRect();
static RECT GetSendBtnRect();
static BOOL IsInputEmpty();
static std::basic_string< TCHAR > ExeDirFile( const TCHAR* szName );
static void OnCaretObjChanging( const PosObjBase* pOld, const PosObjBase* pNew, void* pParam );
static void CheckInputEmptyFlip();
static HMEditorGateway* EnsureCaretGw();
static void UpdateInputCardHeight();
static void Layout();
static HDC GetPaintBuffer( HDC hdcRef, int nW, int nH );
static void FreePaintBuffer();
static LRESULT CALLBACK ToolbarBtnProc( HWND, UINT, WPARAM, LPARAM );
static void PaintToolbarButton( HDC hdc, int nIndex, BOOL bHot, BOOL bPushed );
static void CreateToolbar( HWND hWnd, HINSTANCE hInstance );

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
	int nCardH = ( g_nCardH > 0 ) ? g_nCardH : Px( INPUT_CARD_MIN_H );

	::GetClientRect( hMainWnd, &rc );
	rc.left += Px( INPUT_CARD_MARGIN_X );
	rc.right -= Px( INPUT_CARD_MARGIN_X );
	rc.top = rc.bottom - Px( INPUT_CARD_MARGIN_BOTTOM ) - nCardH;
	rc.bottom = rc.bottom - Px( INPUT_CARD_MARGIN_BOTTOM );
	return rc;
}

static RECT GetChatRect() {
	RECT rc;
	RECT rcCard = GetInputCardRect();

	::GetClientRect( hMainWnd, &rc );
	rc.top += Px( TOOLBAR_HEIGHT );
	rc.bottom = rcCard.top - Px( INPUT_CARD_MARGIN_TOP );
	return rc;
}

// The card grows with the text ( a short message gets a compact box, a long
// one gets room up to the cap, then the editor scrolls inside ) and shrinks
// back when the text goes away. The engine's canvas only ever grows, so its
// canvas-size callback cannot see a shrink; a light tick reads the layout
// engine's cached content height instead ( O(1), see LayoutEngine ).
static void UpdateInputCardHeight() {
	unsigned int uContentH = g_editorInput.GetGateway()->GetCurAllStuffObjTotalHeight();
	int nEditorH = (int)uContentH + Px( 8 );
	int nCardH;

	CheckInputEmptyFlip();   // the tick is the safety net for the caret callback
	if ( nEditorH < Px( INPUT_CARD_MIN_H - 2 * INPUT_EDITOR_INSET ) )
		nEditorH = Px( INPUT_CARD_MIN_H - 2 * INPUT_EDITOR_INSET );
	if ( nEditorH > Px( INPUT_CARD_MAX_H - 2 * INPUT_EDITOR_INSET ) )
		nEditorH = Px( INPUT_CARD_MAX_H - 2 * INPUT_EDITOR_INSET );
	nCardH = nEditorH + Px( 2 * INPUT_EDITOR_INSET );
	if ( nCardH == g_nCardH )
		return;
	g_nCardH = nCardH;
	Layout();
	::InvalidateRect( hMainWnd, NULL, FALSE );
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

// The insert buttons need a caret to insert at. A fresh launch has none until
// the first click into the editor, so "Image" / "GIF" / "Link" / "@" did nothing
// on a cold start; this parks the caret at the top of the ( empty ) document
// first, and the buttons work from the first click.
static HMEditorGateway* EnsureCaretGw() {
	HMEditorGateway* pGw = g_editorInput.GetGateway();
	PosObjBase* pProbe = NULL;
	RECT rcView;
	POINT pt;

	if ( pGw->CreateCurCaretPosObj( &pProbe ) ) {
		pGw->DestroyPosObj( pProbe );
		return pGw;
	}
	pGw->HoldKeyboardInputFocus();
	g_editorInput.GetRect( rcView );
	pt.x = rcView.left + Px( 2 );
	pt.y = rcView.top + Px( 12 );
	pGw->SetNewCaretPos( pt );
	return pGw;
}

// The send button colour and the placeholder follow the empty / non-empty flip
// of the editor ( first char, last delete, clear, paste into an empty box ).
// Only that flip repaints the card: the caret-object callback fires on every
// keystroke, and repainting the card per keystroke is what made typing flicker.
static void CheckInputEmptyFlip() {
	BOOL bEmpty = IsInputEmpty();
	RECT rcCard;

	if ( bEmpty == g_bInputEmpty )
		return;
	g_bInputEmpty = bEmpty;
	rcCard = GetInputCardRect();
	::InvalidateRect( hMainWnd, &rcCard, FALSE );
}

// The engine reports every caret position change here, which is where the flip
// can happen. The document is already changed at this point ( the caret moves
// after the edit ), so the count read here is the post-edit one; the 120ms
// layout tick re-checks as a safety net in case a path misses the callback.
static void OnCaretObjChanging( const PosObjBase* pOld, const PosObjBase* pNew, void* pParam ) {
	UNREFERENCED_PARAMETER( pOld );
	UNREFERENCED_PARAMETER( pNew );
	UNREFERENCED_PARAMETER( pParam );
	CheckInputEmptyFlip();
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
	UpdateInputCardHeight();   // the box shrinks back with the text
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

	while ( GetMessage( &msg, NULL, 0, 0 ) ) {
		TranslateMessage( &msg );
		DispatchMessage( &msg );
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

// ------------------------------------------------------------------ toolbar

// Icon buttons drawn by the host: a tiny window class of our own rather than
// BS_OWNERDRAW, so hover / pressed feedback does not hinge on ODS_HOTTRACK.
// Flat on the toolbar, a rounded plate for hover / pressed, a Segoe MDL2
// Assets glyph where Windows has one ( picture, link, trash ) and a text glyph
// otherwise ( "GIF", "A", "@" ). Tooltips carry the labels the icons lose.
enum { TBTN_PIC = 0, TBTN_GIF, TBTN_FONT, TBTN_LINK, TBTN_MENTION, TBTN_CLEAR, TBTN_COUNT };

struct SToolbarItem {
	int nCtrlId;
	const TCHAR* szTip;
	const TCHAR* szGlyph;     // MDL2 code point, or plain text
	const TCHAR* szFont;      // NULL = Segoe MDL2 Assets
	float fSize;              // em height in 96-dpi px
	BOOL bBold;
};

static const SToolbarItem s_aryToolbar[ TBTN_COUNT ] = {
	{ CTRLID_BTN_INSERTPIC, _T("Insert a picture"),                  _T("\xE91B"), NULL,           16.0f, FALSE },
	{ CTRLID_BTN_INSERTGIF, _T("Insert an animated GIF"),            _T("GIF"),    _T("Segoe UI"),  9.5f, TRUE  },
	{ CTRLID_BTN_FONT,      _T("Font and colour for the selection"), _T("A"),      _T("Georgia"),   15.0f, TRUE  },
	{ CTRLID_BTN_LINK,      _T("Insert a hyperlink"),                _T("\xE71B"), NULL,           16.0f, FALSE },
	{ CTRLID_BTN_MENTION,   _T("Insert an @mention chip"),           _T("@"),      _T("Segoe UI"),  15.0f, FALSE },
	{ CTRLID_BTN_CLEAR,     _T("Clear the transcript"),              _T("\xE74D"), NULL,           16.0f, FALSE },
};

struct SToolbarBtnState {
	int i;
	BOOL bHot;
	BOOL bPushed;
};

static HWND s_aryhToolbarBtn[ TBTN_COUNT ] = { NULL };
static HWND s_hToolTips = NULL;

static void _AddRoundRectPath( Gdiplus::GraphicsPath& path, const RECT& rc, int nD ) {
	if ( nD > rc.right - rc.left )
		nD = rc.right - rc.left;
	if ( nD > rc.bottom - rc.top )
		nD = rc.bottom - rc.top;
	path.AddArc( rc.left, rc.top, nD, nD, 180, 90 );
	path.AddArc( rc.right - nD, rc.top, nD, nD, 270, 90 );
	path.AddArc( rc.right - nD, rc.bottom - nD, nD, nD, 0, 90 );
	path.AddArc( rc.left, rc.bottom - nD, nD, nD, 90, 90 );
	path.CloseFigure();
}

static void PaintToolbarButton( HDC hdc, int nIndex, BOOL bHot, BOOL bPushed ) {
	const SToolbarItem& item = s_aryToolbar[ nIndex ];
	const Gdiplus::FontFamily* pFamily = NULL;
	Gdiplus::FontFamily family( item.szFont ? item.szFont : _T("Segoe MDL2 Assets") );
	RECT rc;

	::GetClientRect( s_aryhToolbarBtn[ nIndex ], &rc );
	// the button owns every pixel of its rect ( hbrBackground = NULL ): the band
// colour goes down first, so the plate goes away with the hot state instead
// of staying as stale pixels
	{
		HBRUSH hBrushBand = ::CreateSolidBrush( CLR_TOOLBAR_BG );
		::FillRect( hdc, &rc, hBrushBand );
		::DeleteObject( hBrushBand );
	}
	Gdiplus::Graphics g( hdc );
	g.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
	g.SetTextRenderingHint( Gdiplus::TextRenderingHintAntiAlias );

	// flat: the band shows through, only hover / pressed gets a plate
	if ( bHot ) {
		COLORREF clr = bPushed ? CLR_TOOLBTN_PUSH : CLR_TOOLBTN_HOVER;
		Gdiplus::GraphicsPath path;
		Gdiplus::SolidBrush brush( Gdiplus::Color( GetRValue( clr ), GetGValue( clr ), GetBValue( clr ) ) );
		_AddRoundRectPath( path, rc, Px( 12 ) );
		g.FillPath( &brush, &path );
	}

	// the glyph, centred; a missing icon font falls back to a generic family
	pFamily = ( family.GetLastStatus() == Gdiplus::Ok ) ? &family : Gdiplus::FontFamily::GenericSansSerif();
	{
		Gdiplus::Font font( pFamily, item.fSize * g_nDpi / 96.0f,
			item.bBold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPixel );
		COLORREF clrGlyph = bHot ? CLR_TOOLBTN_GLYPH_HOT : CLR_TOOLBTN_GLYPH;
		Gdiplus::SolidBrush brushGlyph( Gdiplus::Color( GetRValue( clrGlyph ), GetGValue( clrGlyph ), GetBValue( clrGlyph ) ) );
		Gdiplus::StringFormat fmt;
		Gdiplus::RectF rcDraw( (Gdiplus::REAL)rc.left, (Gdiplus::REAL)rc.top,
			(Gdiplus::REAL)( rc.right - rc.left ), (Gdiplus::REAL)( rc.bottom - rc.top ) );
		fmt.SetAlignment( Gdiplus::StringAlignmentCenter );
		fmt.SetLineAlignment( Gdiplus::StringAlignmentCenter );
		g.DrawString( item.szGlyph, -1, &font, rcDraw, &fmt, &brushGlyph );
	}
}

// The buttons deliberately never SetCapture: a capture change cancels
// TrackMouseEvent's leave tracking, and the plate then sticks on a button the
// pointer has already left. Without a capture, WM_LBUTTONUP only arrives while
// the pointer is still on the button ( exactly the click we want ), and
// WM_MOUSELEAVE cancels a press, the way toolbar buttons behave.
static void ArmToolbarBtnLeave( HWND hWnd ) {
	TRACKMOUSEEVENT tme;

	tme.cbSize = sizeof( tme );
	tme.dwFlags = TME_LEAVE;
	tme.hwndTrack = hWnd;
	tme.dwHoverTime = 0;
	::TrackMouseEvent( &tme );
}

static LRESULT CALLBACK ToolbarBtnProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SToolbarBtnState* p = (SToolbarBtnState*)::GetWindowLongPtr( hWnd, GWLP_USERDATA );

	switch ( message ) {
	case WM_MOUSEMOVE:
		if ( p && !p->bHot ) {
			ArmToolbarBtnLeave( hWnd );
			p->bHot = TRUE;
			::InvalidateRect( hWnd, NULL, FALSE );
		}
		return 0;
	case WM_MOUSELEAVE:
		if ( p ) {
			p->bHot = FALSE;
			p->bPushed = FALSE;   // leaving cancels a press
			::InvalidateRect( hWnd, NULL, FALSE );
		}
		return 0;
	case WM_LBUTTONDOWN:
		if ( p ) {
			p->bPushed = TRUE;
			::InvalidateRect( hWnd, NULL, FALSE );
		}
		return 0;
	case WM_LBUTTONUP:
		if ( p && p->bPushed ) {
			p->bPushed = FALSE;
			::InvalidateRect( hWnd, NULL, FALSE );
			::SendMessage( ::GetParent( hWnd ), WM_COMMAND,
				MAKEWPARAM( s_aryToolbar[ p->i ].nCtrlId, BN_CLICKED ), (LPARAM)hWnd );
		}
		return 0;
	case WM_KEYDOWN:
		// Space / Enter activate, the way a BUTTON does
		if ( p && ( wParam == VK_SPACE || wParam == VK_RETURN ) ) {
			::SendMessage( ::GetParent( hWnd ), WM_COMMAND,
				MAKEWPARAM( s_aryToolbar[ p->i ].nCtrlId, BN_CLICKED ), (LPARAM)hWnd );
			return 0;
		}
		break;
	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = ::BeginPaint( hWnd, &ps );
			if ( p )
				PaintToolbarButton( hdc, p->i, p->bHot, p->bPushed );
			::EndPaint( hWnd, &ps );
		}
		return 0;
	case WM_ERASEBKGND:
		return 1;   // WM_PAINT covers the whole button, no flicker
	case WM_NCDESTROY:
		delete p;
		::SetWindowLongPtr( hWnd, GWLP_USERDATA, 0 );
		break;
	default:
		break;
	}
	return ::DefWindowProc( hWnd, message, wParam, lParam );
}

// "The pointer is over the main window, outside this button" is the reliable
// left-the-button signal. The buttons' own WM_MOUSELEAVE cannot be trusted on
// its own: comctl32's tooltip subclass ( TTF_SUBCLASS ) and the capture
// changes around a click both cancel TrackMouseEvent's leave tracking, which
// left the plate stuck on a clicked button. ptClient == NULL clears all.
static void UpdateToolbarHot( const POINT* ptClient ) {
	for ( int i = 0; i < TBTN_COUNT; ++i ) {
		HWND hWndBtn = s_aryhToolbarBtn[ i ];
		SToolbarBtnState* p;
		RECT rc;
		POINT pt;

		if ( !hWndBtn )
			continue;
		p = (SToolbarBtnState*)::GetWindowLongPtr( hWndBtn, GWLP_USERDATA );
		if ( !p || !( p->bHot || p->bPushed ) )
			continue;
		if ( ptClient ) {
			::GetWindowRect( hWndBtn, &rc );
			pt = *ptClient;
			::ClientToScreen( hMainWnd, &pt );
			if ( ::PtInRect( &rc, pt ) )
				continue;
		}
		p->bHot = FALSE;
		p->bPushed = FALSE;
		::InvalidateRect( hWndBtn, NULL, FALSE );
	}
}

static void CreateToolbar( HWND hWnd, HINSTANCE hInstance ) {
	INITCOMMONCONTROLSEX icc;
	WNDCLASSEX wcex;
	int i;

	// tooltips are a comctl32 class; this registers them ( the manifest
	// already selects comctl32 v6 for the process, this only loads its classes )
	icc.dwSize = sizeof( icc );
	icc.dwICC = ICC_WIN95_CLASSES;
	::InitCommonControlsEx( &icc );

	::ZeroMemory( &wcex, sizeof( wcex ) );
	wcex.cbSize = sizeof( WNDCLASSEX );
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = ToolbarBtnProc;
	wcex.hInstance = hInstance;
	wcex.hCursor = ::LoadCursor( NULL, IDC_HAND );
	wcex.hbrBackground = NULL;
	wcex.lpszClassName = _T("HMEditorDemoToolbarBtn" );
	::RegisterClassEx( &wcex );

	for ( i = 0; i < TBTN_COUNT; ++i ) {
		SToolbarBtnState* p = new SToolbarBtnState();
		HWND hWndBtn;

		p->i = i;
		p->bHot = FALSE;
		p->bPushed = FALSE;
		// the window text is the tooltip string, so the button keeps an
		// accessible name even though it paints a glyph
		hWndBtn = ::CreateWindowEx( 0, _T("HMEditorDemoToolbarBtn"), s_aryToolbar[ i ].szTip,
			WS_CHILD | WS_VISIBLE,
			Px( TOOLBAR_BTN_X0 + i * ( TOOLBAR_BTN_W + TOOLBAR_BTN_GAP ) ), Px( TOOLBAR_BTN_Y ),
			Px( TOOLBAR_BTN_W ), Px( TOOLBAR_BTN_H ),
			hWnd, (HMENU)(INT_PTR)s_aryToolbar[ i ].nCtrlId, hInstance, NULL );
		s_aryhToolbarBtn[ i ] = hWndBtn;
		if ( hWndBtn )
			::SetWindowLongPtr( hWndBtn, GWLP_USERDATA, (LONG_PTR)p );
		else
			delete p;
	}

	// tooltips: TTF_SUBCLASS lets the tooltip relay the buttons' mouse messages
	s_hToolTips = ::CreateWindow( TOOLTIPS_CLASS, NULL, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, hWnd, NULL, hInstance, NULL );
	if ( !s_hToolTips )
		return;
	::SetWindowPos( s_hToolTips, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE );
	::SendMessage( s_hToolTips, TTM_SETMAXTIPWIDTH, 0, Px( 320 ) );
	::SendMessage( s_hToolTips, TTM_SETDELAYTIME, TTDT_INITIAL, 500 );
	::SendMessage( s_hToolTips, TTM_SETDELAYTIME, TTDT_AUTOPOP, 5000 );
	for ( i = 0; i < TBTN_COUNT; ++i ) {
		TOOLINFO ti;

		if ( !s_aryhToolbarBtn[ i ] )
			continue;
		::ZeroMemory( &ti, sizeof( ti ) );
		ti.cbSize = sizeof( ti );
		ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
		ti.hwnd = hWnd;
		ti.uId = (UINT_PTR)s_aryhToolbarBtn[ i ];
		ti.lpszText = (LPTSTR)s_aryToolbar[ i ].szTip;   // read-only: the tooltip never writes it
		::SendMessage( s_hToolTips, TTM_ADDTOOL, 0, (LPARAM)&ti );
	}
}

BOOL InitInstance( HINSTANCE hInstance, int nCmdShow ) {
	HWND hWnd;
	TCHAR szFilePath[ MAX_PATH ];
	TCHAR* pPosBackSlash = NULL;
	LOGFONT lFont;
	int nW = Px( 1000 );
	int nH = Px( 700 );

	hInst = hInstance;
	g_bCountPaints = ( ::GetEnvironmentVariable( _T("HMEDITOR_DEMO_PAINT_COUNT"), NULL, 0 ) > 0 );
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
	CreateToolbar( hWnd, hInstance );
	CStuffObjMention::SetClickSink( OnMentionClicked, NULL );

	// the import side of the chip: the factory must be registered on every editor
	// that may receive such JSON ( paste, drop, InsertJsonData )
	g_editorInput.GetGateway()->RegStuffObjCreator( "mention", CStuffObjMention::CreateMention );

	PreseedChat();

	// first layout: the card height comes from the ( empty ) content, then the
	// tick keeps it in step with the text
	UpdateInputCardHeight();
	::SetTimer( hWnd, TIMERID_AUTOGROW, 120, NULL );

	ShowWindow( hWnd, nCmdShow );
	UpdateWindow( hWnd );
	g_editorInput.GetGateway()->HoldKeyboardInputFocus();
	return TRUE;
}

// ------------------------------------------------------------------ WndProc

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

static RECT GetPlaceholderRect() {
	RECT rcCard = GetInputCardRect();
	RECT rc = rcCard;

	rc.left += Px( INPUT_EDITOR_INSET ) + Px( 2 );
	rc.top += Px( INPUT_EDITOR_INSET );
	rc.right -= Px( 2 * INPUT_EDITOR_INSET + SEND_BTN_LEN + SEND_BTN_GAP );
	rc.bottom -= Px( INPUT_EDITOR_INSET );
	return rc;
}

static void PaintPlaceholder( HDC hdc ) {
	if ( !IsInputEmpty() )
		return;
	RECT rc = GetPlaceholderRect();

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

// ------------------------------------------------------------------ paint buffer

// WM_PAINT composes the whole frame off-screen and copies it in one BitBlt.
// Drawing straight to the screen DC showed every step of the frame - the grey
// background, then the white card over the editor, then the editor's canvas
// blit - which read as a flicker on every repaint of the input card, and the
// transcript showed a blank band between its background fill and its rows.
// The buffer follows the client size and is freed with the window.
static HDC GetPaintBuffer( HDC hdcRef, int nW, int nH ) {
	HBITMAP hbm;

	if ( nW < 1 )
		nW = 1;
	if ( nH < 1 )
		nH = 1;
	if ( g_hdcPaintBuf && ( g_nPaintBufW == nW ) && ( g_nPaintBufH == nH ) )
		return g_hdcPaintBuf;
	FreePaintBuffer();
	g_hdcPaintBuf = ::CreateCompatibleDC( hdcRef );
	if ( !g_hdcPaintBuf )
		return NULL;
	hbm = ::CreateCompatibleBitmap( hdcRef, nW, nH );
	if ( !hbm ) {
		::DeleteDC( g_hdcPaintBuf );
		g_hdcPaintBuf = NULL;
		return NULL;
	}
	g_hbmPaintBufOld = ::SelectObject( g_hdcPaintBuf, hbm );
	g_hbmPaintBuf = hbm;
	g_nPaintBufW = nW;
	g_nPaintBufH = nH;
	return g_hdcPaintBuf;
}

static void FreePaintBuffer() {
	if ( g_hdcPaintBuf ) {
		if ( g_hbmPaintBufOld )
			::SelectObject( g_hdcPaintBuf, g_hbmPaintBufOld );
		::DeleteDC( g_hdcPaintBuf );
		g_hdcPaintBuf = NULL;
	}
	if ( g_hbmPaintBuf ) {
		::DeleteObject( g_hbmPaintBuf );
		g_hbmPaintBuf = NULL;
	}
	g_hbmPaintBufOld = NULL;
	g_nPaintBufW = 0;
	g_nPaintBufH = 0;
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

	// the transcript's scrollbar thumb: hit-test and drag ahead of the editor,
	// which only owns its own rectangle anyway
	if ( message == WM_LBUTTONDOWN || message == WM_MOUSEMOVE || message == WM_LBUTTONUP ) {
		POINT pt = { GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) };
		if ( message == WM_LBUTTONDOWN ) {
			UpdateToolbarHot( &pt );        // a press anywhere off the buttons drops their plates
			if ( g_chatList.OnLButtonDown( pt ) ) {
				::SetCapture( hWnd );
				return 0;
			}
		} else if ( g_chatList.IsDragging() ) {
			if ( message == WM_MOUSEMOVE ) {
				g_chatList.OnMouseMove( pt );
			} else {
				::ReleaseCapture();
				g_chatList.OnLButtonUp();
			}
			return 0;
		} else if ( message == WM_MOUSEMOVE ) {
			g_chatList.OnMouseMove( pt );   // hovering the strip reveals the thumb
			UpdateToolbarHot( &pt );        // and leaving a toolbar button clears its plate
		}
	}
	if ( message == WM_NCMOUSEMOVE )
		UpdateToolbarHot( NULL );           // onto the title bar: no button is under the pointer
	if ( message == WM_CAPTURECHANGED && g_chatList.IsDragging() )
		g_chatList.OnLButtonUp();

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
		if ( wParam == TIMERID_AUTOGROW ) {
			UpdateInputCardHeight();
			return 0;
		}
		if ( wParam == CChatList::TIMERID_SBAR ) {
			g_chatList.OnTimer();
			return 0;
		}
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
					HMEditorGateway* pGw = EnsureCaretGw();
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
					HMEditorGateway* pGw = EnsureCaretGw();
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
				HMEditorGateway* pGw = EnsureCaretGw();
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
				HMEditorGateway* pGw = EnsureCaretGw();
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
			g_editorInput.GetGateway()->HoldKeyboardInputFocus();
			::SetFocus( hWnd );
			::InvalidateRect( hWnd, NULL, FALSE );
			return 0;
		default:
			return DefWindowProc( hWnd, message, wParam, lParam );
		}
		break;

	case WM_PAINT:
		{
			RECT rcClient;
			RECT rcHit;
			RECT rcCard = GetInputCardRect();
			RECT rcBar;
			HDC hdcMem;

			hdc = ::BeginPaint( hWnd, &ps );
			::GetClientRect( hWnd, &rcClient );
			hdcMem = GetPaintBuffer( hdc, rcClient.right, rcClient.bottom );
			if ( !hdcMem )
				hdcMem = hdc;   // no buffer available: compose on screen, as before

			// The frame, back to front; the editor's canvas blit lands on an
			// already-painted card. Only what the update region can show is
			// composed - the BitBlt is clipped to the region by BeginPaint, so
			// the rest of the buffer may stay stale. Typing never gets here at
			// all ( the engine blits its own dirty rect ); the frequent small
			// repaints that do are the scrollbar fade ticks, which must not
			// compose the whole frame.
			{
				HBRUSH hBrushBg = ::CreateSolidBrush( CLR_WINDOW_BG );
				::FillRect( hdcMem, &ps.rcPaint, hBrushBg );
				::DeleteObject( hBrushBg );
			}
			if ( ::IntersectRect( &rcHit, &ps.rcPaint, &g_chatList.GetRect() ) )
				g_chatList.OnPaint( hdcMem, ps.rcPaint );
			rcBar = rcClient;
			rcBar.bottom = rcClient.top + Px( TOOLBAR_HEIGHT );
			if ( ::IntersectRect( &rcHit, &ps.rcPaint, &rcBar ) || ::IntersectRect( &rcHit, &ps.rcPaint, &rcCard ) )
				PaintChrome( hdcMem );
			g_editorInput.UpdateView( hdcMem, ps.rcPaint );
			if ( ::IntersectRect( &rcHit, &ps.rcPaint, &GetPlaceholderRect() ) )
				PaintPlaceholder( hdcMem );
			if ( ::IntersectRect( &rcHit, &ps.rcPaint, &GetSendBtnRect() ) )
				PaintSendButton( hdcMem );

			if ( hdcMem != hdc )
				::BitBlt( hdc, 0, 0, rcClient.right, rcClient.bottom, hdcMem, 0, 0, SRCCOPY );
			if ( g_bCountPaints ) {
				TCHAR szCaption[ 128 ];
				g_uPaintCount++;
				_sntprintf_s( szCaption, _countof( szCaption ), _TRUNCATE, _T("%s  [host paints: %u]"), szTitle, g_uPaintCount );
				::SetWindowText( hWnd, szCaption );
			}
			::EndPaint( hWnd, &ps );
		}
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
		::KillTimer( hWnd, TIMERID_AUTOGROW );
		::KillTimer( hWnd, CChatList::TIMERID_SBAR );
		FreePaintBuffer();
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
