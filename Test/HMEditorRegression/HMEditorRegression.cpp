// HMEditorRegression.cpp : automated regression harness for the HMEditor DLL.
//
// Creates a hidden host window, attaches real editor instances (the DLL is
// linked the same way Demo links it), runs a fixed list of cases and prints
// "HMEditor: REGRESS <name> PASS/FAIL" for each one. The process exit code
// equals the number of failed cases (0 = all green), so a batch/CI step can
// judge the result without parsing output.
//
// This file intentionally contains ASCII only: the toolchain assumes the
// local codepage for sources, and a UTF-8 source with non-ASCII characters
// would trip it (a GBK font-name literal elsewhere once decayed into an
// unusable face name the same way - R34). CJK samples are built from
// (TCHAR)0xXXXX code points.
//
// Regression trigger convention: run run_regression.cmd from the repository
// root after every bug fix / feature lands, and before & after large
// mechanical churn (renames, tree reshuffles). Add one case per fix; never
// edit an existing case to make it pass - fix the product instead.

#include <windows.h>
#include <tchar.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <setjmp.h>
#include <signal.h>
#include <gdiplus.h>
#pragma comment( lib, "gdiplus.lib" )

#include "HMEditor.h"
#include "HMEditorGateway.h"
#include "HMEditorMisc.h"
#include "DragDrop/HMEditorDropTarget.h"
#include "HMEditorCanvas.h"
#include "DataExportJson.h"
#include "HMEditorView.h"
#include "HMEditorCfgParam.h"
#include "HMEditorWndMsgSink.h"
#include "PositionObj.h"
#include "FontDepository.h"
#include "StuffObjPicGdiplus.h"
#include "StuffObjPicGif.h"
#include "StuffObjTxtSeg.h"
#include "StuffObjAttris/StuffObjAttriFont.h"
#include "StuffObjAttris/StuffObjAttriTxtClr.h"
#include "HMEditorScrollable.h"

// ------------------------------------------------------------------ harness

static HWND g_hWndMain = NULL;
static unsigned int g_uFontId = 0;
static int s_nPass = 0;
static int s_nFail = 0;

// Debug builds keep the DLL's assert() alive, and an assert calls abort(),
// which would end the whole run at the first firing one (R2 deliberately
// feeds a NULL pos to InsertJsonData). Catch SIGABRT and longjmp back into
// the test loop instead: the case is reported by name and the remaining
// cases still run. The aborted case's editors are leaked, which a test
// process can afford. assert() itself goes to stderr (no modal dialog) via
// _set_error_mode, so the gate behaves the same head-less and on the desktop.
static jmp_buf g_jmpAssert;
static BOOL g_bInCase = FALSE;

static void __cdecl OnSigAbort( int ) {
	if ( g_bInCase )
		longjmp( g_jmpAssert, 1 );
	signal( SIGABRT, SIG_DFL );
	raise( SIGABRT );
}

#define REG_CHECK( cond, name ) \
	do { \
		if ( !(cond) ) { \
			printf( "HMEditor: REGRESS %s FAIL at %s:%d (%s)\n", \
				(name), __FILE__, __LINE__, #cond ); \
			return FALSE; \
		} \
	} while ( 0 )

static void PumpMessages() {
	MSG msg;
	while ( PeekMessage( &msg, NULL, 0, 0, PM_REMOVE ) ) {
		TranslateMessage( &msg );
		DispatchMessage( &msg );
	}
}

static LRESULT CALLBACK RegWndProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	return ::DefWindowProc( hWnd, message, wParam, lParam );
}

static BOOL CreateHiddenHostWindow( HINSTANCE hInst ) {
	WNDCLASS wc;
	memset( &wc, 0, sizeof(wc) );
	wc.lpfnWndProc = RegWndProc;
	wc.hInstance = hInst;
	wc.lpszClassName = _T("HMEditorRegressionWnd");
	if ( !::RegisterClass( &wc ) )
		return FALSE;
	// deliberately not shown: no WS_VISIBLE
	g_hWndMain = ::CreateWindowEx( 0, wc.lpszClassName, _T("HMEditorRegression"),
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 640, 480,
		NULL, NULL, hInst, NULL );
	return ( g_hWndMain != NULL );
}

// insert text at the current caret position; helper used by many cases
static BOOL InsertTextAtCaret( HMEditorGateway* pGateway, const TCHAR* szText ) {
	PosObjBase* pPosObj = NULL;
	if ( !pGateway->CreateCurCaretPosObj( &pPosObj ) ) {
		printf( "HMEditor: REGRESS detail CreateCurCaretPosObj failed (no current caret?)\n" );
		return FALSE;
	}
	BOOL bRes = pGateway->InsertRawTxtData( pPosObj, g_uFontId, RGB(0,0,0), szText );
	if ( !bRes )
		printf( "HMEditor: REGRESS detail InsertRawTxtData failed (font id valid?)\n" );
	pGateway->DestroyPosObj( pPosObj );
	return bRes;
}

// build a tall document so the canvas has to grow (fires CANVASSIZE events)
static BOOL InsertTallDocument( HMEditorGateway* pGateway, int nLines ) {
	std::basic_string< TCHAR > tstrBlob;
	for ( int i = 0; i < nLines; ++i ) {
		tstrBlob += _T("regression line abcdefghijklmnopqrstuvwxyz 0123456789\r\n");
	}
	return InsertTextAtCaret( pGateway, tstrBlob.c_str() );
}

// export the whole document of an editor to a JSON string
// (valid JSON for import cases is always produced by the exporter itself,
// never hand-written, so the cases do not rot when the format evolves)
static BOOL ExportWholeDocument( HMEditorGateway* pGateway, std::string& strJsonOut ) {
	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	unsigned int uSizeNeed = 0;

	pGateway->PickAll();
	if ( !pGateway->GetPickRange( &pPosObjForward, &pPosObjBackward ) ) {
		printf( "HMEditor: REGRESS detail export: GetPickRange failed\n" );
		return FALSE;
	}
	if ( !pPosObjForward || !pPosObjBackward ) {
		printf( "HMEditor: REGRESS detail export: pick range NULL ends\n" );
		return FALSE;
	}
	if ( !pGateway->ExportDataJson( pPosObjForward, pPosObjBackward, NULL, uSizeNeed ) ) {
		printf( "HMEditor: REGRESS detail export: size query failed\n" );
		return FALSE;
	}
	std::vector< char > aryBuf( uSizeNeed );
	unsigned int uSizeBuf = uSizeNeed;
	if ( !pGateway->ExportDataJson( pPosObjForward, pPosObjBackward, &aryBuf[0], uSizeBuf ) ) {
		printf( "HMEditor: REGRESS detail export: copy-out failed (need %u)\n", uSizeNeed );
		return FALSE;
	}
	strJsonOut.assign( &aryBuf[0] );
	return ( strJsonOut.length() > 0 );
}

// a fresh editor attached to the hidden host window
static HMEditor* NewAttachedEditor( int x, int y, int w, int h ) {
	HMEditor* pEditor = new HMEditor();
	pEditor->AttachWindow( g_hWndMain );
	pEditor->Move( x, y, w, h );
	pEditor->GetGateway()->FlushPendingLayout();
	PumpMessages();

	// simulate one click inside the view: the caret engine creates the
	// initial caret (CaretObjBegin on an empty document) through the
	// message path, so without a click there is no current caret and
	// CreateCurCaretPosObj would fail. Same forwarding a real host does.
	POINT ptClick;
	ptClick.x = x + 5;
	ptClick.y = y + 5;
	BOOL bEat = FALSE;
	LPARAM lParam = MAKELPARAM( ptClick.x, ptClick.y );
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_LBUTTONDOWN, MK_LBUTTON, lParam, &bEat );
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_LBUTTONUP, 0, lParam, &bEat );
	PumpMessages();

	return pEditor;
}

// ------------------------------------------------------------------- cases

// R1: gateway callback registry isolation (fix 2026-10-24 #1).
// CSCC and VLTOCC ids come from two independent counters, so both registries
// hand out overlapping ids. UnRegVLTOCCItem used to forward to
// UnRegCSCCItem, silently destroying the CSCC item and leaving the VLTOCC
// item registered forever (dangling host callback -> crash on scroll).
static unsigned int s_nR1CsccFired = 0;
static unsigned int s_nR1VltoccFired = 0;
static void R1CsccCallback( void* ) { ++s_nR1CsccFired; }
static void R1VltoccCallback( void* ) { ++s_nR1VltoccFired; }

static BOOL TestCase_CallbackRegistry() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();

	unsigned int idCscc = pGateway->RegCSCCItem( R1CsccCallback, NULL );
	unsigned int idVltocc = pGateway->RegVLTOCCItem( R1VltoccCallback, NULL );
	REG_CHECK( idCscc != 0 && idVltocc != 0, "CallbackRegistry" );
	REG_CHECK( idCscc == idVltocc, "CallbackRegistry" ); // pin the collision scenario

	// grow content: CANVASSIZE must reach the CSCC callback
	s_nR1CsccFired = 0; s_nR1VltoccFired = 0;
	REG_CHECK( InsertTallDocument( pGateway, 40 ), "CallbackRegistry" );
	PumpMessages();
	REG_CHECK( s_nR1CsccFired >= 1, "CallbackRegistry" );

	// scroll: SETVIEWLTORIGIN must reach the VLTOCC callback.
	// NOTE: inserting the tall document left the view at the BOTTOM
	// (caret-follow auto-scrolled while the caret moved to the document
	// end), so scroll UP (-3) to make the origin actually change.
	s_nR1CsccFired = 0; s_nR1VltoccFired = 0;
	{
		RECT rcView;
		SIZE sizeCanvas = pGateway->GetCanvasSize();
		POINT ptOriginBefore = pGateway->GetViewLTOriginInCanvas();
		BOOL bMoved = pGateway->MoveViewLines( -3, TRUE );
		POINT ptOriginAfter = pGateway->GetViewLTOriginInCanvas();
		pEditor->GetRect( rcView );
		printf( "HMEditor: REGRESS detail R1 view(%d,%d,%d,%d) canvas(%d,%d) totalH=%d "
			"originBefore(%d,%d) moved=%d originAfter(%d,%d)\n",
			rcView.left, rcView.top, rcView.right, rcView.bottom,
			sizeCanvas.cx, sizeCanvas.cy,
			pGateway->GetCurAllStuffObjTotalHeight(),
			ptOriginBefore.x, ptOriginBefore.y, (int)bMoved,
			ptOriginAfter.x, ptOriginAfter.y );
		REG_CHECK( bMoved, "CallbackRegistry" );
		REG_CHECK( ( ptOriginAfter.y != ptOriginBefore.y ), "CallbackRegistry" );
	}
	PumpMessages();
	REG_CHECK( s_nR1VltoccFired >= 1, "CallbackRegistry" );

	// the actual regression: unregister VLTOCC, both behaviours must flip
	pGateway->UnRegVLTOCCItem( idVltocc );
	s_nR1CsccFired = 0; s_nR1VltoccFired = 0;
	REG_CHECK( pGateway->MoveViewLines( -3, TRUE ), "CallbackRegistry" );
	PumpMessages();
	REG_CHECK( s_nR1VltoccFired == 0, "CallbackRegistry" ); // must NOT fire anymore
	REG_CHECK( InsertTallDocument( pGateway, 40 ), "CallbackRegistry" ); // grow again
	PumpMessages();
	REG_CHECK( s_nR1CsccFired >= 1, "CallbackRegistry" );  // CSCC must survive

	pGateway->UnRegCSCCItem( idCscc );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R2: InsertJsonData argument validation (fix 2026-10-24 #2).
// Both conditions in the gateway were inverted: valid input failed and
// invalid input reached an uninitialized importer.
static BOOL TestCase_InsertJsonData() {
	std::string strJson;
	{
		HMEditor* pEditorScratch = NewAttachedEditor( 10, 10, 300, 150 );
		REG_CHECK( InsertTextAtCaret( pEditorScratch->GetGateway(), _T("json source text") ),
			"InsertJsonData" );
		REG_CHECK( ExportWholeDocument( pEditorScratch->GetGateway(), strJson ),
			"InsertJsonData" );
		delete pEditorScratch;
		PumpMessages();
	}

	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	PosObjBase* pPosObj = NULL;
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "InsertJsonData" );

	REG_CHECK( !pGateway->InsertJsonData( NULL, strJson ), "InsertJsonData" );          // NULL pos
	REG_CHECK( !pGateway->InsertJsonData( pPosObj, std::string("{ not json") ),        // broken json
		"InsertJsonData" );
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "InsertJsonData" );                  // nothing leaked in

	unsigned int uCountBefore = pGateway->GetStuffObjCount();
	REG_CHECK( pGateway->InsertJsonData( pPosObj, strJson ), "InsertJsonData" );       // valid json
	REG_CHECK( pGateway->GetStuffObjCount() > uCountBefore, "InsertJsonData" );

	pGateway->DestroyPosObj( pPosObj );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R3: ExportDataJson two-call buffer protocol (fix 2026-10-24 #3).
// uBufSize used to be overwritten with the required size before the capacity
// check, making the check always false and strcpy unbounded.
static BOOL TestCase_ExportDataJson() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("export protocol sample") ),
		"ExportDataJson" );

	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	pGateway->PickAll();
	REG_CHECK( pGateway->GetPickRange( &pPosObjForward, &pPosObjBackward ), "ExportDataJson" );

	// 1) size query
	unsigned int uSizeNeed = 0;
	REG_CHECK( pGateway->ExportDataJson( pPosObjForward, pPosObjBackward, NULL, uSizeNeed ),
		"ExportDataJson" );
	REG_CHECK( uSizeNeed > 1, "ExportDataJson" );

	// 2) buffer one byte too small must be rejected, and must report the size it needs
	std::vector< char > arySmall( uSizeNeed - 1 );
	unsigned int uSizeSmall = uSizeNeed - 1;
	REG_CHECK( !pGateway->ExportDataJson( pPosObjForward, pPosObjBackward, &arySmall[0], uSizeSmall ),
		"ExportDataJson" );
	REG_CHECK( uSizeSmall == uSizeNeed, "ExportDataJson" );

	// 3) exact-size buffer must succeed and hold the document
	std::vector< char > aryBuf( uSizeNeed );
	unsigned int uSizeBuf = uSizeNeed;
	REG_CHECK( pGateway->ExportDataJson( pPosObjForward, pPosObjBackward, &aryBuf[0], uSizeBuf ),
		"ExportDataJson" );
	REG_CHECK( strstr( &aryBuf[0], "hmeditor_data_exchange_output_format" ) != NULL,
		"ExportDataJson" );

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R4: export -> import round trip between two editors.
static BOOL TestCase_RoundTrip() {
	std::string strJsonA;
	unsigned int uCountA = 0;
	{
		HMEditor* pEditorA = NewAttachedEditor( 10, 10, 300, 150 );
		HMEditorGateway* pGatewayA = pEditorA->GetGateway();
		REG_CHECK( InsertTextAtCaret( pGatewayA, _T("round trip payload abc") ), "RoundTrip" );
		REG_CHECK( ExportWholeDocument( pGatewayA, strJsonA ), "RoundTrip" );
		uCountA = pGatewayA->GetStuffObjCount();
		delete pEditorA;
		PumpMessages();
	}
	REG_CHECK( uCountA > 0, "RoundTrip" );

	HMEditor* pEditorB = NewAttachedEditor( 320, 10, 300, 150 );
	HMEditorGateway* pGatewayB = pEditorB->GetGateway();
	PosObjBase* pPosObj = NULL;
	REG_CHECK( pGatewayB->CreateCurCaretPosObj( &pPosObj ), "RoundTrip" );
	REG_CHECK( pGatewayB->InsertJsonData( pPosObj, strJsonA ), "RoundTrip" );
	REG_CHECK( pGatewayB->GetStuffObjCount() == uCountA, "RoundTrip" );
	pGatewayB->DestroyPosObj( pPosObj );

	std::string strJsonB;
	REG_CHECK( ExportWholeDocument( pGatewayB, strJsonB ), "RoundTrip" );
	REG_CHECK( strJsonA == strJsonB, "RoundTrip" );

	delete pEditorB;
	PumpMessages();
	return TRUE;
}

// R5: basic sanity - two editors on one window stay isolated, undo/redo
// accounting works, and the whole create/destroy cycle is repeatable.
static BOOL TestCase_Smoke() {
	HMEditor* pEditorL = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditor* pEditorR = NewAttachedEditor( 320, 10, 300, 150 );

	REG_CHECK( InsertTextAtCaret( pEditorL->GetGateway(), _T("left side only") ), "Smoke" );
	REG_CHECK( pEditorL->GetGateway()->GetStuffObjCount() > 0, "Smoke" );
	REG_CHECK( pEditorR->GetGateway()->GetStuffObjCount() == 0, "Smoke" );

	unsigned int uCountBefore = pEditorL->GetGateway()->GetStuffObjCount();
	unsigned int uUndoCount = pEditorL->GetGateway()->GetCanUndoCmdCount();
	REG_CHECK( uUndoCount >= 1, "Smoke" );
	pEditorL->GetGateway()->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pEditorL->GetGateway()->GetStuffObjCount() <= uCountBefore, "Smoke" );
	pEditorL->GetGateway()->DoRedoCmd();
	PumpMessages();
	REG_CHECK( pEditorL->GetGateway()->GetStuffObjCount() == uCountBefore, "Smoke" );

	delete pEditorR;
	delete pEditorL;
	PumpMessages();
	return TRUE;
}

// R6: ClearAllContent (fix 2026-10-26 #7).
// The old runtime clear paths (EraseAllStuffObj / DeleteAllStuffObj)
// leaked every object and fired no events, leaving observers dangling.
static BOOL TestCase_ClearAllContent() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("to be cleared") ), "ClearAllContent" );
	REG_CHECK( InsertTallDocument( pGateway, 10 ), "ClearAllContent" );
	REG_CHECK( pGateway->GetStuffObjCount() > 0, "ClearAllContent" );
	REG_CHECK( pGateway->GetCanUndoCmdCount() > 0, "ClearAllContent" );

	pGateway->ClearAllContent();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "ClearAllContent" );
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 0, "ClearAllContent" );

	// the editor must stay fully usable after the clear
	REG_CHECK( InsertTextAtCaret( pGateway, _T("after clear") ), "ClearAllContent" );
	REG_CHECK( pGateway->GetStuffObjCount() > 0, "ClearAllContent" );

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R7: picture insertion pipeline (file load -> layout -> draw).
// Guards the 2026-10-26 ARM64 incident class: image files missing next to
// the exe produced invalid objects and asserted inside CStuffObjPicGif
// layout (StuffObjPicGif.cpp:311). The height delta discriminates a real
// image from a broken one (broken loads lay out as a ~1px line).
static BOOL MakeImagePath( const TCHAR* szName, TCHAR* szBuf, unsigned int uBufCount ) {
	if ( !::GetModuleFileName( NULL, szBuf, uBufCount ) )
		return FALSE;
	TCHAR* pPosBackSlash = _tcsrchr( szBuf, _T('\\') );
	if ( !pPosBackSlash )
		return FALSE;
	_tcsncpy_s( pPosBackSlash + 1, uBufCount - (unsigned int)( pPosBackSlash + 1 - szBuf ), szName, _TRUNCATE );
	return TRUE;
}

static BOOL TestCase_InsertPicture() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();

	TCHAR szPathBmp[ MAX_PATH ];
	TCHAR szPathGif[ MAX_PATH ];
	REG_CHECK( MakeImagePath( _T("Image\\7cpt.bMp"), szPathBmp, MAX_PATH ), "InsertPicture" );
	REG_CHECK( MakeImagePath( _T("Image\\dwa.GIF"), szPathGif, MAX_PATH ), "InsertPicture" );

	unsigned int uCountBefore = pGateway->GetStuffObjCount();
	unsigned int uHeightBefore = pGateway->GetCurAllStuffObjTotalHeight();

	PosObjBase* pPosObj = NULL;
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "InsertPicture" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathBmp ) ), "InsertPicture" );
	pGateway->DestroyPosObj( pPosObj );
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == uCountBefore + 1, "InsertPicture" );
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() > uHeightBefore + 20, "InsertPicture" );   // real bitmap height

	pPosObj = NULL;
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "InsertPicture" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGif( szPathGif ) ), "InsertPicture" );
	pGateway->DestroyPosObj( pPosObj );
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == uCountBefore + 2, "InsertPicture" );
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() > uHeightBefore + 40, "InsertPicture" );   // bitmap line + gif height

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// ---------- keyboard simulation helpers (host-style message forwarding) ----

static void SendKeyDown( HMEditor* pEditor, WPARAM vk ) {
	BOOL bEat = FALSE;
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_KEYDOWN, vk, 0, &bEat );
	PumpMessages();
}

// modifier keys: the engine reads Shift/Ctrl through GetAsyncKeyStateOverride
// (HMEditorMisc.h). keybd_event cannot move that state in a head-less ssh
// session, so the harness holds them through the DLL's test seam instead.
static void HoldModifier( WPARAM vk ) {
	HMEditorSetKeyStateOverride( (int)vk, 1 );
}

static void ReleaseModifier( WPARAM vk ) {
	HMEditorSetKeyStateOverride( (int)vk, -1 );
}

static void ClickInView( HMEditor* pEditor, int x, int y ) {
	BOOL bEat = FALSE;
	LPARAM lParam = MAKELPARAM( x, y );
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_LBUTTONDOWN, MK_LBUTTON, lParam, &bEat );
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_LBUTTONUP, 0, lParam, &bEat );
	PumpMessages();
}

static void SendChar( HMEditor* pEditor, TCHAR ch ) {
	BOOL bEat = FALSE;
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_CHAR, (WPARAM)ch, 0, &bEat );
	PumpMessages();
}

// count total text characters WITHOUT touching the pick state
// (ExportWholeDocument/PickAll leave an active selection behind, which
// turns the next VK_BACK into "delete selection" - correct editor
// behavior, but fatal for keyboard-semantics test cases)
static BOOL EnumCountTextChars( const StuffObjBase* pStuffObj, void* pParam ) {
	// GetTxtData() is not const-qualified; reading through a const_cast is fine here
	CStuffObjTxtSeg* pTxtSeg = dynamic_cast< CStuffObjTxtSeg* >( const_cast< StuffObjBase* >( pStuffObj ) );
	if ( pTxtSeg )
		*( (unsigned int*)pParam ) += (unsigned int)pTxtSeg->GetTxtData().length();
	return TRUE;   // continue enumeration
}

static unsigned int CountTextChars( HMEditorGateway* pGateway ) {
	unsigned int uTotal = 0;
	pGateway->EnumStuffObjs( EnumCountTextChars, &uTotal );
	return uTotal;
}

static BOOL EnumAppendTxt( const StuffObjBase* pStuffObj, void* pParam ) {
	CStuffObjTxtSeg* pTxtSeg = dynamic_cast< CStuffObjTxtSeg* >( const_cast< StuffObjBase* >( pStuffObj ) );
	if ( pTxtSeg )
		*( (std::basic_string< TCHAR >*)pParam ) += pTxtSeg->GetTxtData();
	return TRUE;   // continue enumeration
}

// the document text as one run, objects in order
static std::basic_string< TCHAR > CollectText( HMEditorGateway* pGateway ) {
	std::basic_string< TCHAR > tstrText;
	pGateway->EnumStuffObjs( EnumAppendTxt, &tstrText );
	return tstrText;
}

// R8: VK_BACK across two adjacent text segments (doc/Design.md known bug:
// continuing BACKSPACE at the start of the second segment deleted the whole
// previous segment instead of its last character). Correct behavior: every
// BACKSPACE removes exactly one character and keeps the object count.
static BOOL TestCase_VKBackAcrossSegments() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();

	// two SEPARATE adjacent segments: the raw-text importer always creates
	// a new CStuffObjTxtSeg per call
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abc") ), "VKBackAcrossSegments" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("def") ), "VKBackAcrossSegments" );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "VKBackAcrossSegments" );
	REG_CHECK( CountTextChars( pGateway ) == 6, "VKBackAcrossSegments" );

	// caret sits at the end of "def"; walk left to its start
	SendKeyDown( pEditor, VK_LEFT );
	SendKeyDown( pEditor, VK_LEFT );
	SendKeyDown( pEditor, VK_LEFT );

	// BACKSPACE #1: must delete 'c' (one char), keep both segments
	SendKeyDown( pEditor, VK_BACK );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "VKBackAcrossSegments" ); // whole-segment delete would drop this
	REG_CHECK( CountTextChars( pGateway ) == 5, "VKBackAcrossSegments" );

	// BACKSPACE #2: must delete 'b' - the documented bug fired here
	SendKeyDown( pEditor, VK_BACK );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "VKBackAcrossSegments" );
	REG_CHECK( CountTextChars( pGateway ) == 4, "VKBackAcrossSegments" );

	// BACKSPACE #3 deletes 'a'; the emptied segment object is removed in the
	// same stroke (caret-level handler routes to the object-delete command)
	SendKeyDown( pEditor, VK_BACK );
	REG_CHECK( CountTextChars( pGateway ) == 3, "VKBackAcrossSegments" );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "VKBackAcrossSegments" );
	// BACKSPACE #4: the caret now sits at the document start ("def" moved to
	// the front) - backward delete there is a correct no-op
	SendKeyDown( pEditor, VK_BACK );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "VKBackAcrossSegments" );
	REG_CHECK( CountTextChars( pGateway ) == 3, "VKBackAcrossSegments" );

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R9: DELETE after a picture (doc/Design.md known bug: after deleting the
// picture, the next DELETE removed the whole following string instead of
// its first character).
static BOOL TestCase_DeleteAfterPicture() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();

	TCHAR szPathBmp[ MAX_PATH ];
	REG_CHECK( MakeImagePath( _T("Image\\7cpt.bMp"), szPathBmp, MAX_PATH ), "DeleteAfterPicture" );
	PosObjBase* pPosObj = NULL;
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "DeleteAfterPicture" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathBmp ) ), "DeleteAfterPicture" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("xyz") ), "DeleteAfterPicture" );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "DeleteAfterPicture" ); // [pic][txt]

	// click at the far left of the first line: caret lands before the picture
	ClickInView( pEditor, 12, 12 );

	SendKeyDown( pEditor, VK_DELETE );
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "DeleteAfterPicture" ); // picture gone, text intact

	// the documented bug: this DELETE removed the whole "xyz" segment
	SendKeyDown( pEditor, VK_DELETE );
	std::string strJson;
	REG_CHECK( ExportWholeDocument( pGateway, strJson ), "DeleteAfterPicture" );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "DeleteAfterPicture" ); // segment must survive
	REG_CHECK( strstr( strJson.c_str(), "yz" ) != NULL, "DeleteAfterPicture" ); // exactly 'x' removed

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R10: undo restores a DELETE-removed object and puts the caret back on it
// (Rollback branches on BACK/DELETE; this locks the object+caret round trip).
static BOOL TestCase_UndoDeleteRestore() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();

	TCHAR szPathBmp[ MAX_PATH ];
	REG_CHECK( MakeImagePath( _T("Image\\7cpt.bMp"), szPathBmp, MAX_PATH ), "UndoDeleteRestore" );
	PosObjBase* pPosObj = NULL;
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "UndoDeleteRestore" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathBmp ) ), "UndoDeleteRestore" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("tail") ), "UndoDeleteRestore" );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "UndoDeleteRestore" );

	// delete the picture (caret before it via far-left click), then undo
	ClickInView( pEditor, 12, 12 );
	SendKeyDown( pEditor, VK_DELETE );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "UndoDeleteRestore" );
	unsigned int uUndoCount = pGateway->GetCanUndoCmdCount();
	REG_CHECK( uUndoCount >= 1, "UndoDeleteRestore" );

	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "UndoDeleteRestore" ); // picture restored
	{
		const StuffObjBase* pProbe = NULL;
		printf( "HMEditor: REGRESS detail R10 after undo: count=%u undo=%u redo=%u hitcaret=%d hitcursor=%d\n",
			pGateway->GetStuffObjCount(), pGateway->GetCanUndoCmdCount(), pGateway->GetCanRedoCmdCount(),
			(int)pGateway->GetCurCaretHitTestStuffObj( &pProbe ),
			(int)pGateway->GetCurCursorHitTestStuffObj( &pProbe ) );
	}

	// behavioral caret probe: undo of a forward-delete must leave a LIVE
	// caret at the pre-delete position (before the picture) - pressing
	// DELETE again must remove the picture a second time. A lost caret
	// would make this a no-op (count stays 2).
	SendKeyDown( pEditor, VK_DELETE );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "UndoDeleteRestore" );

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R11: GIF engine teardown in both thread states. The trigger thread is
// created lazily with the first GIF and self-stops when the last GIF
// leaves the document; the engine destructor used to wait on a NULL
// handle in that case (WAIT_FAILED -> assert in Debug) and never closed
// the thread handle on any path.
static BOOL TestCase_GifEngineTeardown() {
	TCHAR szPathGif[ MAX_PATH ];
	REG_CHECK( MakeImagePath( _T("Image\\dwa.GIF"), szPathGif, MAX_PATH ), "GifEngineTeardown" );

	{   // path 1: GIF inserted then removed -> trigger thread self-stopped
		HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
		HMEditorGateway* pGateway = pEditor->GetGateway();
		PosObjBase* pPosObj = NULL;
		REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "GifEngineTeardown" );
		REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGif( szPathGif ) ), "GifEngineTeardown" );
		pGateway->DestroyPosObj( pPosObj );
		REG_CHECK( pGateway->GetStuffObjCount() == 1, "GifEngineTeardown" );
		REG_CHECK( pGateway->DelStuffObjs( 0, 1 ), "GifEngineTeardown" );   // last GIF leaves
		PumpMessages();
		delete pEditor;   // destructor with a NULL thread handle
		PumpMessages();
	}

	{   // path 2: GIF still in the document at destruction -> live-thread join
		HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
		HMEditorGateway* pGateway = pEditor->GetGateway();
		PosObjBase* pPosObj = NULL;
		REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "GifEngineTeardown" );
		REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGif( szPathGif ) ), "GifEngineTeardown" );
		pGateway->DestroyPosObj( pPosObj );
		REG_CHECK( pGateway->GetStuffObjCount() == 1, "GifEngineTeardown" );
		delete pEditor;   // destructor joins the running trigger thread
		PumpMessages();
	}

	return TRUE;
}

struct SegPtrs { const StuffObjBase* ary[2]; int n; };
static BOOL EnumCollectSegs( const StuffObjBase* pStuffObj, void* pParam ) {
	SegPtrs* pSegs = (SegPtrs*)pParam;
	CStuffObjTxtSeg* pTxtSeg = dynamic_cast< CStuffObjTxtSeg* >( const_cast< StuffObjBase* >( pStuffObj ) );
	if ( pTxtSeg && pSegs->n < 2 )
		pSegs->ary[ pSegs->n++ ] = pStuffObj;
	return TRUE;
}

// R12: clicking the left half of a line's first character must keep the
// caret on THAT line (doc/Design.md known bug: the caret jumped to the
// end of the previous line).
static BOOL TestCase_LineStartClick() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();

	// two lines: "abc" / "def" - one raw-text import splits on \r\n
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abc\r\ndef") ), "LineStartClick" );
	REG_CHECK( pGateway->GetStuffObjCount() == 3, "LineStartClick" );   // abc, LineFeed, def

	SegPtrs segs = { { NULL, NULL }, 0 };
	pGateway->EnumStuffObjs( EnumCollectSegs, &segs );
	REG_CHECK( segs.n == 2 && segs.ary[0] != NULL && segs.ary[1] != NULL, "LineStartClick" );

	// make sure the view shows the top of the document, then click just
	// inside the left edge of the second line (both lines share the font,
	// so the second line starts at half the total height)
	pGateway->SetViewLTOriginInCanvas( POINT{ 0, 0 } );
	PumpMessages();
	unsigned int uTotalH = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uTotalH > 8, "LineStartClick" );
	ClickInView( pEditor, 12, 10 + (int)uTotalH / 2 + 2 );

	const StuffObjBase* pCaretHit = NULL;
	REG_CHECK( pGateway->GetCurCaretHitTestStuffObj( &pCaretHit ), "LineStartClick" );
	REG_CHECK( pCaretHit == segs.ary[1], "LineStartClick" );   // must sit on "def", not "abc"

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// read the line index of a pick-range endpoint
static BOOL GetPosLineIndex( const PosObjBase* pPosObj, HMEditorRoot* pRoot, unsigned int& uLineIndex ) {
	unsigned int uX; unsigned int uH;
	return pPosObj && pPosObj->GetPosition( uLineIndex, uX, uH, pRoot );
}

// R13: Shift+Up must keep extending the selection upward across a tall
// picture line (doc/Design.md known bug: selection froze when crossing a
// large image). Layout: [text][big picture][text]; caret into the last
// line, two Shift+Up strokes - the selection start must climb from the
// picture line to the first text line.
static BOOL TestCase_ShiftUpAcrossPicture() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();

	TCHAR szPathBmp[ MAX_PATH ];
	REG_CHECK( MakeImagePath( _T("Image\\7cpt.bMp"), szPathBmp, MAX_PATH ), "ShiftUpAcrossPicture" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aaa\r\n") ), "ShiftUpAcrossPicture" );   // line 1
	PosObjBase* pPosObj = NULL;
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "ShiftUpAcrossPicture" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathBmp ) ), "ShiftUpAcrossPicture" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("\r\nccc") ), "ShiftUpAcrossPicture" );   // line 3
	REG_CHECK( pGateway->GetStuffObjCount() == 5, "ShiftUpAcrossPicture" );              // aaa LF pic LF ccc

	// click into the last line (near the bottom of the content)
	unsigned int uTotalH = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uTotalH > 40, "ShiftUpAcrossPicture" );
	ClickInView( pEditor, 20, 10 + (int)uTotalH - 6 );

	// hold Shift through the test seam (pick handlers read the key state), press Up twice.
	// collect results first, release the key BEFORE any assert can bail out.
	HoldModifier( VK_SHIFT );
	const PosObjBase* pFwd = NULL;
	const PosObjBase* pBwd = NULL;
	BOOL bRange1 = FALSE, bPos1 = FALSE, bRange2 = FALSE, bPos2 = FALSE;
	unsigned int uLineFwd1 = 0xFFFFFFFF, uLineFwd2 = 0xFFFFFFFF;

	SendKeyDown( pEditor, VK_UP );
	bRange1 = pGateway->GetPickRange( &pFwd, &pBwd );
	if ( bRange1 )
		bPos1 = GetPosLineIndex( pFwd, pGateway->GetEditorRoot(), uLineFwd1 );

	SendKeyDown( pEditor, VK_UP );
	bRange2 = pGateway->GetPickRange( &pFwd, &pBwd );
	if ( bRange2 )
		bPos2 = GetPosLineIndex( pFwd, pGateway->GetEditorRoot(), uLineFwd2 );

	ReleaseModifier( VK_SHIFT );

	REG_CHECK( bRange1 && bPos1, "ShiftUpAcrossPicture" );
	REG_CHECK( uLineFwd1 == 1, "ShiftUpAcrossPicture" );          // selection covers [pic .. line3]
	REG_CHECK( bRange2 && bPos2, "ShiftUpAcrossPicture" );
	REG_CHECK( uLineFwd2 == 0, "ShiftUpAcrossPicture" );          // must climb across the picture to line 1

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R14: first-line height stability across a width resize (doc/Design.md
// known bug: leading LineFeed + a character whose font height was raised,
// then stretching the window, changed the FIRST line's height).
static BOOL TestCase_FirstLineHeightStability() {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();

	// [LineFeed][abc]: line 1 is the empty leading line, line 2 holds "abc"
	REG_CHECK( InsertTextAtCaret( pGateway, _T("\r\n") ), "FirstLineHeightStability" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abc") ), "FirstLineHeightStability" );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "FirstLineHeightStability" );
	pGateway->FlushPendingLayout();
	unsigned int uH0 = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uH0 > 8, "FirstLineHeightStability" );

	// raise the font height of "abc" (bottom of line 2 selects the segment)
	LOGFONT lFont;
	memset( &lFont, 0, sizeof(LOGFONT) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -32;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	unsigned int uBigFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	{
		PosObjBase* pPosBegin = NULL;
		PosObjBase* pPosEnd = NULL;
		REG_CHECK( pGateway->CreatePosObj( 1, uH0 - 2, &pPosBegin ), "FirstLineHeightStability" );
		REG_CHECK( pGateway->CreatePosObj( 200, uH0 - 2, &pPosEnd ), "FirstLineHeightStability" );
		HMEditorGateway::stuffobjattri_container_type containerAttri;
		StuffObjAttriFont* pAttriFont = new StuffObjAttriFont( uBigFontId );
		containerAttri.push_back( pAttriFont );
		pGateway->SetAttributes( pPosBegin, pPosEnd, containerAttri, FALSE );
		pGateway->DestroyPosObj( pPosBegin );
		pGateway->DestroyPosObj( pPosEnd );
		delete pAttriFont;    // the command clones attributes
	}
	pGateway->FlushPendingLayout();
	unsigned int uH1 = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uH1 > uH0, "FirstLineHeightStability" );     // bigger font applied

	// the "stretch": width change + settle, twice - no content change, so
	// the total height must stay put (the bug moved the FIRST line's height)
	pEditor->Move( 10, 10, 260, 150 );
	pGateway->FlushPendingLayout();
	unsigned int uH2 = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uH2 == uH1, "FirstLineHeightStability" );

	pEditor->Move( 10, 10, 300, 150 );
	pGateway->FlushPendingLayout();
	unsigned int uH3 = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uH3 == uH1, "FirstLineHeightStability" );

	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( uBigFontId );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R15: segment-based line breaking (TxtBreaker): a latin word is atomic -
// it moves to the next line whole instead of breaking at any character.
// Calibrated against the same font at runtime, no hardcoded metrics. Two
// wide reference editors read xFull = width("aabbcc dd") and xMid =
// width("aabbcc d") (boundary past the first 'd'); the boundary past the
// trailing space follows arithmetically: xSpace = 2*xMid - xFull, both
// subtractions removing the same 'd' width. Editor A is one pixel narrower
// than xFull, so the word "dd" cannot fit on line 0 as a whole. Segment
// breaking leaves the caret right after the trailing space (uX == xSpace);
// the old character-greedy fill would also take the first 'd' onto line 0
// (uX == xMid), which is what this case pins out.
static unsigned int GetCaretXByFarRightClick( HMEditor* pEditor, HMEditorGateway* pGateway, int x, int y ) {
	ClickInView( pEditor, x, y );
	PosObjBase* pPosObj = NULL;
	unsigned int uLineIndex = 0;
	unsigned int uX = 0;
	unsigned int uH = 0;
	if ( !pGateway->CreateCurCaretPosObj( &pPosObj ) )
		return 0xFFFFFFFF;
	BOOL bRes = pPosObj->GetPosition( uLineIndex, uX, uH, pGateway->GetEditorRoot() );
	pGateway->DestroyPosObj( pPosObj );
	return bRes ? uX : 0xFFFFFFFF;
}

static BOOL TestCase_TxtSegWordBreak() {
	unsigned int uXFull = 0xFFFFFFFF;
	unsigned int uXMid = 0xFFFFFFFF;
	unsigned int uXSpace = 0;
	unsigned int uHSingleLine = 0;
	unsigned int uXA = 0;
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	std::basic_string< TCHAR > tstrWord;

	// calibrate: xFull = width("aabbcc dd"), xMid = width("aabbcc d")
	pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aabbcc dd") ), "TxtSegWordBreak" );
	uXFull = GetCaretXByFarRightClick( pEditor, pGateway, 10 + 400 - 12, 10 + 8 );
	REG_CHECK( uXFull != 0xFFFFFFFF, "TxtSegWordBreak" );
	delete pEditor;
	PumpMessages();

	pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aabbcc d") ), "TxtSegWordBreak" );
	uXMid = GetCaretXByFarRightClick( pEditor, pGateway, 10 + 400 - 12, 10 + 8 );
	uHSingleLine = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uXMid != 0xFFFFFFFF && uXMid < uXFull, "TxtSegWordBreak" );
	delete pEditor;
	PumpMessages();

	// xSpace = width("aabbcc "): both subtractions remove the same 'd' width
	uXSpace = 2 * uXMid - uXFull;
	REG_CHECK( uXSpace < uXMid, "TxtSegWordBreak" );

	// one pixel narrower than xFull: the word "dd" cannot fit line 0 whole
	pEditor = NewAttachedEditor( 10, 10, (int)uXFull - 1, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aabbcc dd") ), "TxtSegWordBreak" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() > uHSingleLine + 10, "TxtSegWordBreak" );   // the text wrapped
	pGateway->SetViewLTOriginInCanvas( POINT{ 0, 0 } );
	uXA = GetCaretXByFarRightClick( pEditor, pGateway, 10 + (int)uXFull - 1 - 2, 10 + 8 );
	printf( "HMEditor: REGRESS detail R15 xFull=%u xMid=%u xSpace=%u xA=%u\n",
		uXFull, uXMid, uXSpace, uXA );
	REG_CHECK( uXA == uXSpace, "TxtSegWordBreak" );   // line 0 ends after "aabbcc ", "dd" moved down whole
	delete pEditor;
	PumpMessages();

	// a single word far wider than the view: the emergency per-character
	// fill still makes progress and the document stays one object
	pEditor = NewAttachedEditor( 10, 10, 90, 150 );
	pGateway = pEditor->GetGateway();
	tstrWord.assign( 48, _T('m') );
	REG_CHECK( InsertTextAtCaret( pGateway, tstrWord.c_str() ), "TxtSegWordBreak" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() > uHSingleLine * 4, "TxtSegWordBreak" );   // split across several lines
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "TxtSegWordBreak" );   // still a single segment object
	delete pEditor;
	PumpMessages();

	return TRUE;
}

// R16: layout matrix for the segment-based line breaking - multi-line
// wraps, CJK per-character breaking, mixed CJK/latin runs, exact-fit and
// degenerate widths, space runs, surrogate pairs, mid-text edits and
// resizes. Every expectation is calibrated at runtime (the width of a text
// is the far-right caret x of a wide editor holding exactly that text; the
// line count is total height / single-line height, one font's lines all
// being equally tall), so nothing depends on font metrics. The source here
// stays ASCII: CJK characters are built from code points.
static unsigned int MeasureTxtWidth( const std::basic_string< TCHAR >& tstrTxt ) {
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	unsigned int uX = 0xFFFFFFFF;

	if ( InsertTextAtCaret( pGateway, tstrTxt.c_str() ) )
		uX = GetCaretXByFarRightClick( pEditor, pGateway, 10 + 400 - 12, 10 + 8 );
	delete pEditor;
	PumpMessages();
	return uX;
}

static BOOL TestCase_TxtSegWrapMatrix() {
	unsigned int uH1 = 0;
	unsigned int uW2 = 0;          // width("aa bb")
	unsigned int uSp = 0;          // width of one space
	unsigned int uWcc = 0;         // width("cc")
	unsigned int uWaaa = 0;        // width("aaa")
	unsigned int uWWei = 0;        // width of one CJK character
	unsigned int uWAbc = 0;        // width("abc")
	unsigned int uWAbcd = 0;       // width("abcd")
	unsigned int uWa = 0;          // width("a")
	unsigned int uWEmoji = 0;
	unsigned int uX = 0;
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	std::basic_string< TCHAR > tstrTxt;
	std::string strJsonA;
	std::string strJsonB;

	// calibrate: single-line height and the reference widths
	pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aa") ), "TxtSegWrapMatrix" );
	uH1 = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uH1 > 8, "TxtSegWrapMatrix" );
	delete pEditor;
	PumpMessages();
	uW2 = MeasureTxtWidth( _T("aa bb") );
	REG_CHECK( uW2 != 0xFFFFFFFF, "TxtSegWrapMatrix" );
	tstrTxt.assign( 1, (TCHAR)0x5FAE );   // one CJK character
	uWWei = MeasureTxtWidth( tstrTxt );
	REG_CHECK( ( uWWei != 0xFFFFFFFF ) && ( uWWei < uW2 ), "TxtSegWrapMatrix" );
	uWAbc = MeasureTxtWidth( _T("abc") );
	uWAbcd = MeasureTxtWidth( _T("abcd") );
	uWa = MeasureTxtWidth( _T("a") );
	uSp = MeasureTxtWidth( _T("a a") ) - 2 * uWa;   // one space: "a a" holds two
	uWcc = MeasureTxtWidth( _T("cc") );
	uWaaa = MeasureTxtWidth( _T("aaa") );
	REG_CHECK( ( uWAbc != 0xFFFFFFFF ) && ( uWAbcd != 0xFFFFFFFF ) && ( uWa != 0xFFFFFFFF ) && ( uWcc != 0xFFFFFFFF ) && ( uSp > 0 ) && ( uSp < uWa ), "TxtSegWrapMatrix" );

	// 1) exactly three word-wrapped lines, and the boundaries of lines 0
	// and 1 both verified by caret position. a continuation line pays the
	// leading space, so the view is width("aa bb") + one space + 2 wide:
	// every line takes two words plus the space that trails them
	pEditor = NewAttachedEditor( 10, 10, (int)uW2 + (int)uSp + 2, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aa bb cc dd ee ff") ), "TxtSegWrapMatrix" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 3, "TxtSegWrapMatrix" );
	// the click sits one pixel past line 0's own content, so it takes the
	// caret engine's line-end fallback, which clamps to the line's end
	// boundary: width("aa bb ") exactly - proving line 0 ends there
	uX = GetCaretXByFarRightClick( pEditor, pGateway, 10 + (int)uW2 + (int)uSp + 1, 10 + 4 );
	printf( "HMEditor: REGRESS detail R16 W2=%u sp=%u x0=%u Wcc=%u H1=%u\n",
		uW2, uSp, uX, uWcc, uH1 );
	REG_CHECK( uX == uW2 + uSp, "TxtSegWrapMatrix" );                 // line 0 ends after "aa bb "
	// a click past a line's own content crosses into the caret hit test's
	// fallback paths, so line 1 is probed mid-content instead: a click one
	// pixel inside width("cc") lands in the second 'c' or the space after
	// it, and the caret x equals width("cc") only if line 1 really begins
	// with "cc" - i.e. line 0 wrapped exactly after "aa bb "
	uX = GetCaretXByFarRightClick( pEditor, pGateway, 10 + (int)uWcc - 1, 10 + (int)uH1 + 4 );
	REG_CHECK( uX == uWcc, "TxtSegWrapMatrix" );                      // line 1 begins with "cc"
	delete pEditor;
	PumpMessages();

	// 2) CJK breaks per character, the latin run between stays atomic:
	// width("abc") + 2 gives [wei][abc][ruan] on three lines
	tstrTxt.assign( 1, (TCHAR)0x5FAE );
	tstrTxt += _T("abc");
	tstrTxt += (TCHAR)0x8F6F;
	pEditor = NewAttachedEditor( 10, 10, (int)uWAbc + 2, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, tstrTxt.c_str() ), "TxtSegWrapMatrix" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 3, "TxtSegWrapMatrix" );
	uX = GetCaretXByFarRightClick( pEditor, pGateway, 10 + (int)uWWei / 2, 10 + 4 );
	REG_CHECK( uX == 0, "TxtSegWrapMatrix" );                         // line 0 holds only the CJK character
	// mid-content probe of line 1: a click one pixel past width("a")
	// lands in the first half of 'b', and the caret x equals width("a")
	// only if line 1 begins with "a" - the latin run moved down whole
	uX = GetCaretXByFarRightClick( pEditor, pGateway, 10 + (int)uWa + 1, 10 + (int)uH1 + 4 );
	REG_CHECK( uX == uWa, "TxtSegWrapMatrix" );                       // line 1 holds "abc" whole
	delete pEditor;
	PumpMessages();

	// 3) boundary widths: a word exactly as wide as the view stays on one
	// line; one more word wraps; and a 1px view degenerates to one
	// character per line through the emergency fill
	pEditor = NewAttachedEditor( 10, 10, (int)uWAbcd, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abcd") ), "TxtSegWrapMatrix" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1, "TxtSegWrapMatrix" );
	delete pEditor;
	PumpMessages();

	pEditor = NewAttachedEditor( 10, 10, (int)uWAbcd + 1, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abcd ef") ), "TxtSegWrapMatrix" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 2, "TxtSegWrapMatrix" );
	delete pEditor;
	PumpMessages();

	pEditor = NewAttachedEditor( 10, 10, 100, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abc") ), "TxtSegWrapMatrix" );
	pEditor->Move( 10, 10, 1, 150 );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 3, "TxtSegWrapMatrix" );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "TxtSegWrapMatrix" );
	delete pEditor;
	PumpMessages();

	// 4) a run of two spaces is one segment: the view exactly holds "a"
	// plus it, so "b" wraps and the second line starts after the run
	pEditor = NewAttachedEditor( 10, 10, (int)uWa + (int)uSp * 2, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("a  b") ), "TxtSegWrapMatrix" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 2, "TxtSegWrapMatrix" );
	uX = GetCaretXByFarRightClick( pEditor, pGateway, 10 + (int)uWa / 2 + (int)uSp, 10 + (int)uH1 + 4 );
	REG_CHECK( uX != 0xFFFFFFFF, "TxtSegWrapMatrix" );
	delete pEditor;
	PumpMessages();

	// 4b) the zero-width space is a break opportunity: "aaa" + U+200B +
	// "aaaa" in a view one 'a' wider than width("aaa") breaks right after
	// the ZWSP, so line 0 holds exactly "aaa". a glued run (the ZWSP
	// holding the word together) would emergency-fill one more 'a' onto
	// line 0, which the line-end clamp probe tells apart
	tstrTxt.assign( _T("aaa") );
	tstrTxt += (TCHAR)0x200B;
	tstrTxt += _T("aaaa");
	pEditor = NewAttachedEditor( 10, 10, (int)uWaaa + (int)uWa + 2, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, tstrTxt.c_str() ), "TxtSegWrapMatrix" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 2, "TxtSegWrapMatrix" );
	uX = GetCaretXByFarRightClick( pEditor, pGateway, 10 + (int)uWaaa + (int)uWa + 1, 10 + 4 );
	REG_CHECK( uX == uWaaa, "TxtSegWrapMatrix" );   // line 0 ends right after "aaa" + ZWSP
	delete pEditor;
	PumpMessages();

	// 5) a surrogate pair is one unit: emoji on a line of its own, the
	// text survives a JSON round trip uncut
	tstrTxt.assign( 1, (TCHAR)0xD83D );
	tstrTxt += (TCHAR)0xDE00;
	uWEmoji = MeasureTxtWidth( tstrTxt );
	REG_CHECK( uWEmoji != 0xFFFFFFFF, "TxtSegWrapMatrix" );
	tstrTxt += _T("x");
	pEditor = NewAttachedEditor( 10, 10, (int)uWEmoji + 2, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, tstrTxt.c_str() ), "TxtSegWrapMatrix" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 2, "TxtSegWrapMatrix" );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "TxtSegWrapMatrix" );
	REG_CHECK( ExportWholeDocument( pGateway, strJsonA ), "TxtSegWrapMatrix" );
	delete pEditor;
	PumpMessages();

	pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "TxtSegWrapMatrix" );
	REG_CHECK( pGateway->InsertJsonData( pPosObj, strJsonA ), "TxtSegWrapMatrix" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( ExportWholeDocument( pGateway, strJsonB ), "TxtSegWrapMatrix" );
	REG_CHECK( strJsonA == strJsonB, "TxtSegWrapMatrix" );   // the pair survived the round trip uncut
	delete pEditor;
	PumpMessages();

	// 6) mid-text edit re-segments and re-lays out. raw-text insertion always
	// creates a NEW TxtSeg object (the merge-into-segment path is the typing
	// one), so the Z run is a second segment: [aa bb cc][ZZZZZZ] lays out as
	// "aa bb " / "cc" / emergency-split Z run / leftover Z = four lines
	pEditor = NewAttachedEditor( 10, 10, (int)uW2 + (int)uSp + 2, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aa bb cc") ), "TxtSegWrapMatrix" );
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 2, "TxtSegWrapMatrix" );
	ClickInView( pEditor, 10 + (int)uW2 / 2, 10 + (int)uH1 + 4 );   // caret at the end of line 1
	tstrTxt.assign( 6, _T('Z') );
	REG_CHECK( InsertTextAtCaret( pGateway, tstrTxt.c_str() ), "TxtSegWrapMatrix" );
	pGateway->FlushPendingLayout();
	PumpMessages();
	printf( "HMEditor: REGRESS detail R16 after-insert chars=%u totalH=%u expect=%u\n",
		CountTextChars( pGateway ), pGateway->GetCurAllStuffObjTotalHeight(), uH1 * 4 );
	REG_CHECK( CountTextChars( pGateway ) == 14, "TxtSegWrapMatrix" );
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 4, "TxtSegWrapMatrix" );
	SendKeyDown( pEditor, VK_BACK );
	SendKeyDown( pEditor, VK_BACK );
	SendKeyDown( pEditor, VK_BACK );
	SendKeyDown( pEditor, VK_BACK );
	SendKeyDown( pEditor, VK_BACK );
	SendKeyDown( pEditor, VK_BACK );
	pGateway->FlushPendingLayout();
	REG_CHECK( CountTextChars( pGateway ) == 8, "TxtSegWrapMatrix" );
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 2, "TxtSegWrapMatrix" );
	pGateway->DoUndoCmd();   // undoes the LAST backspace only: six presses, six commands
	PumpMessages();
	REG_CHECK( CountTextChars( pGateway ) == 9, "TxtSegWrapMatrix" );
	pGateway->DoRedoCmd();
	PumpMessages();
	REG_CHECK( CountTextChars( pGateway ) == 8, "TxtSegWrapMatrix" );
	delete pEditor;
	PumpMessages();

	// 7) resize re-lays out on word boundaries: two lines, one line, back
	pEditor = NewAttachedEditor( 10, 10, (int)uW2 + (int)uSp + 2, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aa bb cc dd") ), "TxtSegWrapMatrix" );
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 2, "TxtSegWrapMatrix" );
	pEditor->Move( 10, 10, (int)uW2 * 3, 150 );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1, "TxtSegWrapMatrix" );
	pEditor->Move( 10, 10, (int)uW2 + (int)uSp + 2, 150 );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 * 2, "TxtSegWrapMatrix" );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R17: undo/redo stack limits. Each raw-text insert is one command and one
// new segment object, so the object count observes command effects exactly.
// The undo stack caps at 200 (MAX_CMD_CACHE_COUNT) by dropping the OLDEST
// commands - their effects stay in the document. A new command clears the
// redo stack; empty-stack undo/redo calls are safe no-ops.
static BOOL TestCase_UndoRedoLimit() {
	unsigned int uIndex = 0;
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;

	pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	pGateway = pEditor->GetGateway();

	// fill to the cap: 200 commands, then push past it - the oldest five
	// commands are evicted, their objects stay
	for ( uIndex = 0; uIndex < 200; ++uIndex )
		REG_CHECK( InsertTextAtCaret( pGateway, _T("x") ), "UndoRedoLimit" );
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 200, "UndoRedoLimit" );
	REG_CHECK( pGateway->GetStuffObjCount() == 200, "UndoRedoLimit" );
	for ( ; uIndex < 205; ++uIndex )
		REG_CHECK( InsertTextAtCaret( pGateway, _T("x") ), "UndoRedoLimit" );
	PumpMessages();
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 200, "UndoRedoLimit" );   // capped, oldest evicted
	REG_CHECK( pGateway->GetStuffObjCount() == 205, "UndoRedoLimit" );

	// undo everything: the 200 newest commands roll back, the five whose
	// commands were evicted keep their objects
	for ( uIndex = 0; uIndex < 100; ++uIndex )
		pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 105, "UndoRedoLimit" );
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 100, "UndoRedoLimit" );
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 100, "UndoRedoLimit" );
	for ( ; uIndex < 200; ++uIndex )
		pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 5, "UndoRedoLimit" );   // the five evicted effects remain
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 0, "UndoRedoLimit" );
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 200, "UndoRedoLimit" );

	// an empty-stack undo is a safe no-op
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 5, "UndoRedoLimit" );
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 0, "UndoRedoLimit" );

	// redo everything back
	for ( uIndex = 0; uIndex < 200; ++uIndex )
		pGateway->DoRedoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 205, "UndoRedoLimit" );
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 200, "UndoRedoLimit" );
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "UndoRedoLimit" );

	// an empty-stack redo is a safe no-op
	pGateway->DoRedoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 205, "UndoRedoLimit" );
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "UndoRedoLimit" );

	// a new command after some undos clears the redo stack
	for ( uIndex = 0; uIndex < 3; ++uIndex )
		pGateway->DoUndoCmd();
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 3, "UndoRedoLimit" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("y") ), "UndoRedoLimit" );
	PumpMessages();
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "UndoRedoLimit" );   // cleared by the new command
	REG_CHECK( pGateway->GetStuffObjCount() == 203, "UndoRedoLimit" );
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 198, "UndoRedoLimit" );

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R18: command object lifecycles. A command owns what its effect detached
// from the document - a delete holds its objects, a rolled-back insert
// holds its own - and every destructive transition of the command stacks
// (a new command clearing the redo stack, ClearCmdCache, eviction past the
// 200 cap) must free exactly what it owns and nothing more. Font refcounts
// make the invisible visible: every text object holds one reference to its
// font while it lives, so the count traces object lifetimes. Engine facts
// the arithmetic leans on: a raw-text insert at a caret a CLICK produced on
// text (a CPosObjTxtSeg) SPLITS the segment (front clone shown, origin held
// for rollback); the caret an insert leaves is a stone anchor, so chained
// inserts append plain new segments; a click on a picture picks it (object
// selection has no caret by design) - a caret behind a picture comes from
// clicking below the content. SetAttribute stages assert command counts
// only - font attributes hold references of their own.
static BOOL TestCase_CmdLifecycle() {
	unsigned int uRefBase = 0;
	unsigned int uIndex = 0;
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObjBegin = NULL;
	PosObjBase* pPosObjEnd = NULL;
	TCHAR szPathPic[ MAX_PATH ];
	HMEditorGateway::stuffobjattri_container_type containerAttri;

	// A1) a rolled-back INSERT dies when a new command clears the redo
	// stack: it must free the object it holds (its font ref drops)
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	uRefBase = FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("x") ), "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 1, "CmdLifecycle" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 1, "CmdLifecycle" );   // held by the rolled-back command
	ClickInView( pEditor, 15, 15 );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("y") ), "CmdLifecycle" );   // clears the redo stack
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 1, "CmdLifecycle" );   // x freed, y holds the ref now
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "CmdLifecycle" );
	delete pEditor;
	PumpMessages();

	// A2) a rolled-back DELETE dies the same way: it must NOT free the
	// objects that are back in the document. the victim is a picture (no
	// font reference, no split semantics). a picture-only document offers
	// no text caret to click for - a click on the picture picks it, and a
	// click past the content maps to its line; object selection carries no
	// caret by design - so the redo stack is cleared with a coordinate
	// SetAttribute, which needs no caret at all
	REG_CHECK( MakeImagePath( _T("Image\\7cpt.bMp"), szPathPic, MAX_PATH ), "CmdLifecycle" );
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObjBegin ), "CmdLifecycle" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObjBegin, new CStuffObjPicGdiplus( szPathPic ) ), "CmdLifecycle" );
	pGateway->DestroyPosObj( pPosObjBegin );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase, "CmdLifecycle" );
	REG_CHECK( pGateway->DelStuffObjs( 0, 1 ), "CmdLifecycle" );
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "CmdLifecycle" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdLifecycle" );
	REG_CHECK( pGateway->CreatePosObj( 10, 12, &pPosObjBegin ), "CmdLifecycle" );
	REG_CHECK( pGateway->CreatePosObj( 100, 12, &pPosObjEnd ), "CmdLifecycle" );
	containerAttri.clear();
	containerAttri.push_back( new StuffObjAttriFont( g_uFontId ) );
	pGateway->SetAttributes( pPosObjBegin, pPosObjEnd, containerAttri, FALSE );
	pGateway->DestroyPosObj( pPosObjBegin );
	pGateway->DestroyPosObj( pPosObjEnd );
	delete containerAttri.front();
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "CmdLifecycle" );   // the delete command died rolled back
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdLifecycle" );   // the picture survived its dead command
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 2, "CmdLifecycle" );   // the picture insert and the attribute command (its attribute clones hold refs, so no refcount assert here)
	delete pEditor;
	PumpMessages();

	// A2b) the mid-segment insert splits the segment (the ToTxtSeg
	// command): it holds the origin for rollback and creates the half
	// clone plus the new run - then dies rolled back with the redo stack
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("ab") ), "CmdLifecycle" );
	ClickInView( pEditor, 15, 15 );   // inside "ab": the insert splits it
	REG_CHECK( InsertTextAtCaret( pGateway, _T("Y") ), "CmdLifecycle" );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "CmdLifecycle" );   // the back-half clone and Y
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 3, "CmdLifecycle" );   // origin held + clone + Y
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 3, "CmdLifecycle" );   // clone and Y still held by the rolled-back command
	ClickInView( pEditor, 200, 15 );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("z") ), "CmdLifecycle" );   // splits "ab" again AND clears the redo stack
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 3, "CmdLifecycle" );   // the old command freed clone+Y (-2), the z split holds origin (+1) and shows clone+z (+2)
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "CmdLifecycle" );
	delete pEditor;
	PumpMessages();

	// A3) typing and backspace live in one segment (no object ownership):
	// WM_CHAR merges, VK_BACK deletes a char, undo/redo ride along
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("ab") ), "CmdLifecycle" );
	ClickInView( pEditor, 280, 15 );   // caret at the end of "ab"
	SendChar( pEditor, _T('c') );
	REG_CHECK( CountTextChars( pGateway ) == 3, "CmdLifecycle" );
	SendKeyDown( pEditor, VK_BACK );
	REG_CHECK( CountTextChars( pGateway ) == 2, "CmdLifecycle" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( CountTextChars( pGateway ) == 3, "CmdLifecycle" );
	ClickInView( pEditor, 15, 15 );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("z") ), "CmdLifecycle" );   // clears the redo stack
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "CmdLifecycle" );
	REG_CHECK( CountTextChars( pGateway ) == 4, "CmdLifecycle" );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "CmdLifecycle" );
	delete pEditor;
	PumpMessages();

	// A4) SetAttribute: command counts only (attributes hold font refs of
	// their own)
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("s") ), "CmdLifecycle" );
	REG_CHECK( pGateway->CreatePosObj( 10, 12, &pPosObjBegin ), "CmdLifecycle" );
	REG_CHECK( pGateway->CreatePosObj( 100, 12, &pPosObjEnd ), "CmdLifecycle" );
	containerAttri.clear();
	containerAttri.push_back( new StuffObjAttriFont( g_uFontId ) );
	pGateway->SetAttributes( pPosObjBegin, pPosObjEnd, containerAttri, FALSE );
	pGateway->DestroyPosObj( pPosObjBegin );
	pGateway->DestroyPosObj( pPosObjEnd );
	delete containerAttri.front();
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 2, "CmdLifecycle" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 1, "CmdLifecycle" );
	ClickInView( pEditor, 15, 15 );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("t") ), "CmdLifecycle" );
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "CmdLifecycle" );   // the attribute command died rolled back
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "CmdLifecycle" );
	delete pEditor;
	PumpMessages();
	printf( "HMEditor: REGRESS detail R18 after-A4 ref=%u base=%u\n",
		FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ), uRefBase );

	// A5) a rolled-back DELETE-PICKED keeps its objects; the redo-clearing
	// command is a coordinate SetAttribute because the undo restored a
	// selection (no caret, R10 semantics)
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("a") ), "CmdLifecycle" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("b") ), "CmdLifecycle" );
	pGateway->PickAll();
	REG_CHECK( pGateway->DelStuffObjsPicked(), "CmdLifecycle" );
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "CmdLifecycle" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "CmdLifecycle" );
	REG_CHECK( pGateway->CreatePosObj( 10, 12, &pPosObjBegin ), "CmdLifecycle" );
	REG_CHECK( pGateway->CreatePosObj( 100, 12, &pPosObjEnd ), "CmdLifecycle" );
	containerAttri.clear();
	containerAttri.push_back( new StuffObjAttriFont( g_uFontId ) );
	pGateway->SetAttributes( pPosObjBegin, pPosObjEnd, containerAttri, FALSE );
	pGateway->DestroyPosObj( pPosObjBegin );
	pGateway->DestroyPosObj( pPosObjEnd );
	delete containerAttri.front();
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "CmdLifecycle" );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "CmdLifecycle" );   // two plain inserts: the caret an insert leaves is a stone anchor, so "b" appended without splitting (the attribute command holds refs, so no refcount assert here)
	delete pEditor;
	PumpMessages();

	// B) ClearCmdCache with active effects: the delete command must free
	// the objects it holds, the insert commands must leave theirs in the
	// document, and the editor must stay usable
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("x") ), "CmdLifecycle" );
	REG_CHECK( pGateway->DelStuffObjs( 0, 1 ), "CmdLifecycle" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("z") ), "CmdLifecycle" );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdLifecycle" );
	printf( "HMEditor: REGRESS detail R18 B pre-clear ref=%u base=%u\n",
		FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ), uRefBase );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 2, "CmdLifecycle" );   // z in the doc + x held by the delete command
	pGateway->ClearCmdCache();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdLifecycle" );   // z survived
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 1, "CmdLifecycle" );   // x freed with its command
	REG_CHECK( ( pGateway->GetCanUndoCmdCount() == 0 ) && ( pGateway->GetCanRedoCmdCount() == 0 ), "CmdLifecycle" );
	ClickInView( pEditor, 15, 15 );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("w") ), "CmdLifecycle" );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "CmdLifecycle" );   // still usable
	delete pEditor;
	PumpMessages();

	// C) eviction: the victim delete command dies while its effect is
	// active, deep past the 200 cap. the fillers are pictures - a text
	// filler would split the segment before it and tangle the refcount
	// arithmetic (and a picture holds no font reference at all)
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("victim") ), "CmdLifecycle" );
	REG_CHECK( pGateway->DelStuffObjs( 0, 1 ), "CmdLifecycle" );
	for ( uIndex = 0; uIndex < 200; ++uIndex ) {
		pPosObjBegin = NULL;
		REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObjBegin ), "CmdLifecycle" );
		REG_CHECK( pGateway->InsertStuffObj( pPosObjBegin, new CStuffObjPicGdiplus( szPathPic ) ), "CmdLifecycle" );
		pGateway->DestroyPosObj( pPosObjBegin );
	}
	PumpMessages();
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 200, "CmdLifecycle" );
	REG_CHECK( pGateway->GetStuffObjCount() == 200, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase, "CmdLifecycle" );   // the victim ref died with the evicted delete command
	for ( uIndex = 0; uIndex < 200; ++uIndex )
		pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase, "CmdLifecycle" );
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 200, "CmdLifecycle" );
	delete pEditor;
	PumpMessages();

	// D) insert/delete churn across the cap, then teardown of the last
	// held object through ClearCmdCache
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	for ( uIndex = 0; uIndex < 102; ++uIndex ) {
		REG_CHECK( InsertTextAtCaret( pGateway, _T("a") ), "CmdLifecycle" );
		REG_CHECK( pGateway->DelStuffObjs( 0, 1 ), "CmdLifecycle" );
	}
	REG_CHECK( InsertTextAtCaret( pGateway, _T("q") ), "CmdLifecycle" );
	PumpMessages();
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 200, "CmdLifecycle" );
	REG_CHECK( pGateway->GetCanRedoCmdCount() == 0, "CmdLifecycle" );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 101, "CmdLifecycle" );   // q in the doc + 100 deleted "a"s held by the delete commands still in the stack (the five evicted commands freed theirs)
	pGateway->ClearCmdCache();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase + 1, "CmdLifecycle" );
	REG_CHECK( pGateway->DelStuffObjs( 0, 1 ), "CmdLifecycle" );
	pGateway->ClearCmdCache();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "CmdLifecycle" );
	REG_CHECK( FONTDEPOSITORY_INSTANCE->GetFontRefCount( g_uFontId ) == uRefBase, "CmdLifecycle" );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R19: command behavior matrix. R18 pinned object ownership; this case
// pins the editing semantics of each command reachable from the API.
// CCmdDeleteStuffObj (the keyboard object-delete command) is already
// covered by R8/R9/R10. CCmdDeleteStuffObjById lives only on the OLE
// drag-move path, whose modal DoDragDrop loop cannot run inside a
// harness - a documented blind spot (its destructor is the same owned-
// objects pattern R18 locks for the array twin).
static BOOL TestCase_CmdBehavior() {
	unsigned int uWa = 0;
	unsigned int uWab = 0;
	unsigned int uWabc = 0;
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	PosObjBase* pPosObjEnd = NULL;
	StuffObjBase* aryStuffObj[ 3 ];
	TCHAR szPathPic[ MAX_PATH ];
	SegPtrs segs;
	HMEditorGateway::stuffobjattri_container_type containerAttriSet;
	HMEditorGateway::stuffobjattri_container_type containerAttriGet;
	HMEditorGateway::stuffobjattri_container_type::iterator itAttri;
	BOOL bColorFound = FALSE;
	std::basic_string< TCHAR > tstrGot;

	uWa = MeasureTxtWidth( _T("a") );
	uWab = MeasureTxtWidth( _T("ab") );
	uWabc = MeasureTxtWidth( _T("abc") );
	REG_CHECK( ( uWa != 0xFFFFFFFF ) && ( uWab != 0xFFFFFFFF ) && ( uWabc != 0xFFFFFFFF ), "CmdBehavior" );

	// 1) a raw insert at a clicked-in-text caret splits mid-segment:
	// "abcd" cut at the middle gives [ab][XY][cd]; undo and redo round-trip
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abcd") ), "CmdBehavior" );
	ClickInView( pEditor, 10 + (int)uWab, 10 + 4 );   // the boundary inside "abcd"
	REG_CHECK( InsertTextAtCaret( pGateway, _T("XY") ), "CmdBehavior" );
	REG_CHECK( pGateway->GetStuffObjCount() == 3, "CmdBehavior" );
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("abXYcd"), "CmdBehavior" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdBehavior" );
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("abcd"), "CmdBehavior" );
	pGateway->DoRedoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 3, "CmdBehavior" );
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("abXYcd"), "CmdBehavior" );
	delete pEditor;
	PumpMessages();

	// 2) a typed character at the same caret MERGES into the segment
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abcd") ), "CmdBehavior" );
	ClickInView( pEditor, 10 + (int)uWab, 10 + 4 );
	SendChar( pEditor, _T('Q') );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdBehavior" );   // merged, not split
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("abQcd"), "CmdBehavior" );
	pGateway->DoUndoCmd();
	PumpMessages();
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("abcd"), "CmdBehavior" );
	delete pEditor;
	PumpMessages();

	// 3) a typed character with an active selection REPLACES it (first
	// verification of the selection-mode typing semantics; two undos land
	// on the original text whether the replace is one command or two)
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abcd") ), "CmdBehavior" );
	pGateway->PickAll();
	SendChar( pEditor, _T('Z') );
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdBehavior" );
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("Z"), "CmdBehavior" );
	pGateway->DoUndoCmd();
	pGateway->DoUndoCmd();
	PumpMessages();
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("abcd"), "CmdBehavior" );
	delete pEditor;
	PumpMessages();

	// 4) deleting a selection that CUTS into a segment: select "bc" of
	// "abcd" (click after "abc", then shift-click after "a") - the delete
	// shows the half-parts ["a"]["d"], undo restores the whole run
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abcd") ), "CmdBehavior" );
	ClickInView( pEditor, 10 + (int)uWabc + 1, 10 + 4 );   // boundary after "abc"
	HoldModifier( VK_SHIFT );
	ClickInView( pEditor, 10 + (int)uWa + 1, 10 + 4 );   // extend to the boundary after "a"
	ReleaseModifier( VK_SHIFT );
	REG_CHECK( pGateway->DelStuffObjsPicked(), "CmdBehavior" );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "CmdBehavior" );
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("ad"), "CmdBehavior" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "CmdBehavior" );
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("abcd"), "CmdBehavior" );
	pGateway->DoRedoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "CmdBehavior" );
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("ad"), "CmdBehavior" );
	delete pEditor;
	PumpMessages();

	// 5) in-segment forward delete: the caret after 'a', DELETE removes
	// exactly 'b'
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abcd") ), "CmdBehavior" );
	ClickInView( pEditor, 10 + (int)uWa + 1, 10 + 4 );
	SendKeyDown( pEditor, VK_DELETE );
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("acd"), "CmdBehavior" );
	delete pEditor;
	PumpMessages();

	// 6) bulk insert: three objects in one call land in order; undo and
	// redo round-trip the count
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( MakeImagePath( _T("Image\\7cpt.bMp"), szPathPic, MAX_PATH ), "CmdBehavior" );
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "CmdBehavior" );
	aryStuffObj[ 0 ] = new CStuffObjTxtSeg( _T("x"), g_uFontId, RGB(0,0,0), pGateway->GetCanvas() );
	aryStuffObj[ 1 ] = new CStuffObjTxtSeg( _T("y"), g_uFontId, RGB(0,0,0), pGateway->GetCanvas() );
	aryStuffObj[ 2 ] = new CStuffObjPicGdiplus( szPathPic );
	REG_CHECK( pGateway->InsertStuffObjs( pPosObj, aryStuffObj, 3 ), "CmdBehavior" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( pGateway->GetStuffObjCount() == 3, "CmdBehavior" );
	tstrGot = CollectText( pGateway );
	REG_CHECK( tstrGot == _T("xy"), "CmdBehavior" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "CmdBehavior" );
	pGateway->DoRedoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 3, "CmdBehavior" );
	delete pEditor;
	PumpMessages();

	// 7) the color attribute: set, verify through GetAttributes, undo
	// removes, redo restores (range begin inside the FIRST HALF of the
	// first character, so the range covers the segment without cutting it)
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("colored") ), "CmdBehavior" );
	REG_CHECK( pGateway->CreatePosObj( 2, 12, &pPosObj ), "CmdBehavior" );
	REG_CHECK( pGateway->CreatePosObj( 100, 12, &pPosObjEnd ), "CmdBehavior" );
	containerAttriSet.clear();
	containerAttriSet.push_back( new StuffObjAttriTxtClr( RGB( 12, 34, 56 ) ) );
	pGateway->SetAttributes( pPosObj, pPosObjEnd, containerAttriSet, FALSE );
	pGateway->DestroyPosObj( pPosObj );
	pGateway->DestroyPosObj( pPosObjEnd );
	delete containerAttriSet.front();

	segs.n = 0;
	pGateway->EnumStuffObjs( EnumCollectSegs, &segs );
	REG_CHECK( ( segs.n == 1 ) && ( segs.ary[ 0 ] != NULL ), "CmdBehavior" );
	containerAttriGet.clear();
	( (CStuffObjTxtSeg*)const_cast< StuffObjBase* >( segs.ary[ 0 ] ) )->GetAttributes( containerAttriGet, pGateway->GetEditorRoot() );
	bColorFound = FALSE;
	for ( itAttri = containerAttriGet.begin(); itAttri != containerAttriGet.end(); ++itAttri ) {
		if ( ( (*itAttri)->GetType() == STUFFOBJATTRIBUTETYPE_TEXT_COLOR )
			&& ( ((StuffObjAttriTxtClr*)(*itAttri))->GetColor() == RGB( 12, 34, 56 ) ) )
			bColorFound = TRUE;
		delete (*itAttri);
	}
	REG_CHECK( bColorFound, "CmdBehavior" );
	pGateway->DoUndoCmd();
	PumpMessages();
	segs.n = 0;
	pGateway->EnumStuffObjs( EnumCollectSegs, &segs );
	containerAttriGet.clear();
	( (CStuffObjTxtSeg*)const_cast< StuffObjBase* >( segs.ary[ 0 ] ) )->GetAttributes( containerAttriGet, pGateway->GetEditorRoot() );
	bColorFound = FALSE;
	for ( itAttri = containerAttriGet.begin(); itAttri != containerAttriGet.end(); ++itAttri ) {
		if ( ( (*itAttri)->GetType() == STUFFOBJATTRIBUTETYPE_TEXT_COLOR )
			&& ( ((StuffObjAttriTxtClr*)(*itAttri))->GetColor() == RGB( 12, 34, 56 ) ) )
			bColorFound = TRUE;
		delete (*itAttri);
	}
	REG_CHECK( !bColorFound, "CmdBehavior" );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// clipboard helpers for R20: write a foreign CF_UNICODETEXT, read what
// the editor wrote in CF_UNICODETEXT and in the private JSON format
static BOOL WriteClipboardText( const TCHAR* szText ) {
	HGLOBAL hglb = NULL;
	TCHAR* ptstrCopy = NULL;
	size_t sizeBuf = 0;

	if ( !::OpenClipboard( g_hWndMain ) )
		return FALSE;
	::EmptyClipboard();
	sizeBuf = ( _tcslen( szText ) + 1 ) * sizeof( TCHAR );
	hglb = ::GlobalAlloc( GMEM_MOVEABLE, sizeBuf );
	if ( !hglb ) {
		::CloseClipboard();
		return FALSE;
	}
	ptstrCopy = (TCHAR*)::GlobalLock( hglb );
	memcpy( ptstrCopy, szText, sizeBuf );
	::GlobalUnlock( hglb );
	if ( !::SetClipboardData( CF_UNICODETEXT, hglb ) ) {
		::GlobalFree( hglb );
		::CloseClipboard();
		return FALSE;
	}
	::CloseClipboard();
	return TRUE;
}

static BOOL ReadClipboardText( std::basic_string< TCHAR >& tstrText ) {
	HANDLE hData = NULL;
	TCHAR* ptstrData = NULL;
	BOOL bRes = FALSE;

	if ( !::OpenClipboard( g_hWndMain ) )
		return FALSE;
	hData = ::GetClipboardData( CF_UNICODETEXT );
	if ( hData ) {
		ptstrData = (TCHAR*)::GlobalLock( hData );
		if ( ptstrData ) {
			tstrText = ptstrData;
			::GlobalUnlock( hData );
			bRes = TRUE;
		}
	}
	::CloseClipboard();
	return bRes;
}

static BOOL ReadClipboardCustomFmt( std::string& strData ) {
	unsigned int uFmt = 0;
	HANDLE hData = NULL;
	char* pszData = NULL;
	BOOL bRes = FALSE;

	uFmt = ::RegisterClipboardFormat( CF_NAME_HMEDITOR_DATAEXPORT_JSON );
	if ( !uFmt )
		return FALSE;
	if ( !::OpenClipboard( g_hWndMain ) )
		return FALSE;
	hData = ::GetClipboardData( uFmt );
	if ( hData ) {
		pszData = (char*)::GlobalLock( hData );
		if ( pszData ) {
			strData = pszData;
			::GlobalUnlock( hData );
			bRes = TRUE;
		}
	}
	::CloseClipboard();
	return bRes;
}

// R20: clipboard exchange. DoPaste reads a foreign CF_UNICODETEXT written
// by the harness; DoCopy writes both CF_UNICODETEXT and the private JSON
// format (both checked straight from the clipboard); pasting that private
// format into a fresh editor preserves text, font and color; DoCut is
// copy plus delete, and undo restores it.
static BOOL TestCase_Clipboard() {
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	SegPtrs segs;
	HMEditorGateway::stuffobjattri_container_type containerAttriGet;
	HMEditorGateway::stuffobjattri_container_type::iterator itAttri;
	BOOL bColorFound = FALSE;
	BOOL bFontFound = FALSE;
	BOOL bCustomStillThere = FALSE;
	BOOL bTextStillThere = FALSE;
	COLORREF clrActual = 0;
	unsigned int uFontActual = 0;
	const char* pszR = NULL;
	std::basic_string< TCHAR > tstrText;
	std::string strJson;

	// 1) paste a foreign CF_UNICODETEXT
	REG_CHECK( WriteClipboardText( _T("world") ), "Clipboard" );
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->DoPaste();
	PumpMessages();
	tstrText = CollectText( pGateway );
	REG_CHECK( tstrText == _T("world"), "Clipboard" );
	delete pEditor;
	PumpMessages();

	// 2) copy colored text: the clipboard holds the plain text and the
	// private JSON format with the description, the text and the color
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "Clipboard" );
	REG_CHECK( pGateway->InsertRawTxtData( pPosObj, g_uFontId, RGB( 90, 80, 70 ), _T("hello") ), "Clipboard" );
	pGateway->DestroyPosObj( pPosObj );
	pGateway->PickAll();
	pGateway->DoCopy();
	PumpMessages();
	REG_CHECK( ReadClipboardText( tstrText ), "Clipboard" );
	REG_CHECK( tstrText == _T("hello"), "Clipboard" );
	REG_CHECK( ReadClipboardCustomFmt( strJson ), "Clipboard" );
	pszR = strstr( strJson.c_str(), "\"R\"" );
	printf( "HMEditor: REGRESS detail R20 custom-fmt len=%u near-R=%.24s\n",
		(unsigned int)strJson.length(), pszR ? pszR : "(no R)" );
	REG_CHECK( strstr( strJson.c_str(), "hmeditor_data_exchange_output_format" ) != NULL, "Clipboard" );
	REG_CHECK( strstr( strJson.c_str(), "hello" ) != NULL, "Clipboard" );
	REG_CHECK( ( strstr( strJson.c_str(), "\"R\": 90" ) != NULL ) || ( strstr( strJson.c_str(), "\"R\" : 90" ) != NULL ), "Clipboard" );
	delete pEditor;
	PumpMessages();

	// 3) paste the private format into a fresh editor: text, font and
	// color survive the round trip
	bCustomStillThere = ReadClipboardCustomFmt( strJson );
	bTextStillThere = ReadClipboardText( tstrText );
	printf( "HMEditor: REGRESS detail R20 pre-paste custom=%d text=%d\n",
		(int)bCustomStillThere, (int)bTextStillThere );
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->DoPaste();
	PumpMessages();
	tstrText = CollectText( pGateway );
	REG_CHECK( tstrText == _T("hello"), "Clipboard" );
	segs.n = 0;
	pGateway->EnumStuffObjs( EnumCollectSegs, &segs );
	REG_CHECK( ( segs.n == 1 ) && ( segs.ary[ 0 ] != NULL ), "Clipboard" );
	containerAttriGet.clear();
	( (CStuffObjTxtSeg*)const_cast< StuffObjBase* >( segs.ary[ 0 ] ) )->GetAttributes( containerAttriGet, pGateway->GetEditorRoot() );
	bColorFound = FALSE;
	bFontFound = FALSE;
	for ( itAttri = containerAttriGet.begin(); itAttri != containerAttriGet.end(); ++itAttri ) {
		if ( (*itAttri)->GetType() == STUFFOBJATTRIBUTETYPE_TEXT_COLOR )
			clrActual = ((StuffObjAttriTxtClr*)(*itAttri))->GetColor();
		if ( (*itAttri)->GetType() == STUFFOBJATTRIBUTETYPE_FONT )
			uFontActual = ((StuffObjAttriFont*)(*itAttri))->GetFontId();
		if ( ( (*itAttri)->GetType() == STUFFOBJATTRIBUTETYPE_TEXT_COLOR )
			&& ( ((StuffObjAttriTxtClr*)(*itAttri))->GetColor() == RGB( 90, 80, 70 ) ) )
			bColorFound = TRUE;
		if ( ( (*itAttri)->GetType() == STUFFOBJATTRIBUTETYPE_FONT )
			&& ( ((StuffObjAttriFont*)(*itAttri))->GetFontId() == g_uFontId ) )
			bFontFound = TRUE;
		delete (*itAttri);
	}
	printf( "HMEditor: REGRESS detail R20 pasted color=%06x font=%u (want %06x %u)\n",
		(unsigned int)clrActual, uFontActual, (unsigned int)RGB( 90, 80, 70 ), g_uFontId );
	REG_CHECK( bColorFound && bFontFound, "Clipboard" );
	delete pEditor;
	PumpMessages();

	// 4) cut is copy plus delete, and undoable
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("cutme") ), "Clipboard" );
	pGateway->PickAll();
	pGateway->DoCut();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "Clipboard" );
	REG_CHECK( ReadClipboardText( tstrText ), "Clipboard" );
	REG_CHECK( tstrText == _T("cutme"), "Clipboard" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( CountTextChars( pGateway ) == 5, "Clipboard" );
	delete pEditor;
	PumpMessages();

	// 5) a paste of the cut content restores it elsewhere
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->DoPaste();
	PumpMessages();
	tstrText = CollectText( pGateway );
	REG_CHECK( tstrText == _T("cutme"), "Clipboard" );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// one Ctrl+wheel notch through the WMPZoomScale path (the handler reads
// the real async Ctrl state, so it is synthesized like R13's Shift)
static void SendCtrlWheel( HMEditor* pEditor, short zDelta ) {
	BOOL bEat = FALSE;

	HoldModifier( VK_CONTROL );
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_MOUSEWHEEL,
		MAKEWPARAM( 0, zDelta ), MAKELPARAM( 60, 20 ), &bEat );
	PumpMessages();
	ReleaseModifier( VK_CONTROL );
	PumpMessages();
}

// R21: Ctrl+wheel zoom. One notch in steps the scale by 1 (RAW is 10,
// so 10% per notch, clamped to [1,40]) and the whole document re-measures
// in the scaled font: heights grow, text stays; a notch out returns to
// the RAW layout EXACTLY; zooming far past the cap clamps at 40, where a
// single-line height is exactly 4x (cell*40/10), and 39 notches out land
// back on the RAW height.
static BOOL TestCase_ZoomScale() {
	unsigned int uH0 = 0;
	unsigned int uH1 = 0;
	unsigned int uIndex = 0;
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	std::basic_string< TCHAR > tstrText;

	// growth and exact return on a two-line document
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aaa\r\nbbb") ), "ZoomScale" );
	pGateway->FlushPendingLayout();
	uH0 = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uH0 > 16, "ZoomScale" );
	SendCtrlWheel( pEditor, 120 );   // zoom 10 -> 11
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() > uH0, "ZoomScale" );
	tstrText = CollectText( pGateway );
	REG_CHECK( tstrText == _T("aaabbb"), "ZoomScale" );   // the line feed exports no text
	SendCtrlWheel( pEditor, -120 );   // zoom 11 -> 10
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH0, "ZoomScale" );   // the RAW layout, exactly
	delete pEditor;
	PumpMessages();

	// the cap: a single line has no line feed, so the height is pure cell
	// arithmetic - cell*40/10 is exactly 4*cell
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aaa") ), "ZoomScale" );
	pGateway->FlushPendingLayout();
	uH0 = pGateway->GetCurAllStuffObjTotalHeight();
	for ( uIndex = 0; uIndex < 60; ++uIndex )
		SendCtrlWheel( pEditor, 120 );
	uH1 = pGateway->GetCurAllStuffObjTotalHeight();
	printf( "HMEditor: REGRESS detail R21 H0=%u Hmax=%u\n", uH0, uH1 );
	REG_CHECK( uH1 == uH0 * 4, "ZoomScale" );   // clamped at 40
	tstrText = CollectText( pGateway );
	REG_CHECK( tstrText == _T("aaa"), "ZoomScale" );
	for ( uIndex = 0; uIndex < 30; ++uIndex )
		SendCtrlWheel( pEditor, -120 );   // 40 - 30 = RAW(10): the cap ate the other 30 of the 60 notches in
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH0, "ZoomScale" );   // back on RAW
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R22: the Scrollable decorator - the first regression instantiation of
// HMEditorScrollable. A plain wheel notch scrolls by whole lines through
// its own message sink: with SetWheelScrollLines(1) one notch moves the
// view origin by exactly one line height on a uniform document.
static BOOL TestCase_Scrollable() {
	unsigned int uTotalH = 0;
	unsigned int uLineH = 0;
	unsigned int uBottom = 0;
	POINT ptOriginBefore;
	POINT ptOriginAfter;
	unsigned int uIndex = 0;
	BOOL bEat = FALSE;
	std::basic_string< TCHAR > tstrDoc;
	HMEditorScrollable editorScrollable;

	editorScrollable.AttachWindow( g_hWndMain );
	editorScrollable.Move( 320, 10, 200, 150 );
	editorScrollable.GetGateway()->FlushPendingLayout();
	// click inside the scrollable view: the caret for insertion, through
	// the scrollable own sink like a host forwards
	editorScrollable.GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_LBUTTONDOWN, MK_LBUTTON,
		MAKELPARAM( 330, 20 ), &bEat );
	editorScrollable.GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_LBUTTONUP, 0,
		MAKELPARAM( 330, 20 ), &bEat );
	PumpMessages();

	// ten uniform lines: nine line feeds, no trailing one (a trailing LF
	// would open an eleventh, empty line)
	for ( uIndex = 0; uIndex < 9; ++uIndex )
		tstrDoc += _T("aaa\r\n");
	tstrDoc += _T("aaa");
	REG_CHECK( InsertTextAtCaret( editorScrollable.GetGateway(), tstrDoc.c_str() ), "Scrollable" );
	editorScrollable.GetGateway()->FlushPendingLayout();
	editorScrollable.GetGateway()->SetViewLTOriginInCanvas( POINT{ 0, 0 } );
	PumpMessages();
	uTotalH = editorScrollable.GetGateway()->GetCurAllStuffObjTotalHeight();
	uLineH = uTotalH / 10;
	REG_CHECK( ( uLineH > 8 ) && ( uTotalH % 10 == 0 ), "Scrollable" );   // uniform lines, exact division

	// the view sits at the BOTTOM after insertion (caret-follow), so the
	// notches scroll UP; one notch, one line - magnitude asserted
	editorScrollable.SetWheelScrollLines( 1 );
	ptOriginBefore = editorScrollable.GetGateway()->GetViewLTOriginInCanvas();
	editorScrollable.GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_MOUSEWHEEL,
		MAKEWPARAM( 0, 120 ), MAKELPARAM( 330, 20 ), &bEat );
	PumpMessages();
	ptOriginAfter = editorScrollable.GetGateway()->GetViewLTOriginInCanvas();
	printf( "HMEditor: REGRESS detail R22 originBefore=%d originAfter=%d lineH=%u\n",
		ptOriginBefore.y, ptOriginAfter.y, uLineH );
	REG_CHECK( ( ptOriginAfter.y != ptOriginBefore.y )
		&& ( ( (unsigned int)( ptOriginAfter.y - ptOriginBefore.y ) == uLineH )
			|| ( (unsigned int)( ptOriginBefore.y - ptOriginAfter.y ) == uLineH ) ), "Scrollable" );
	REG_CHECK( CountTextChars( editorScrollable.GetGateway() ) == 30, "Scrollable" );   // content intact

	// SetWheelScrollLines(3): three lines per notch, from the bottom again
	// (from 66 the three lines would clamp at 0 and move only 66)
	uBottom = ( uTotalH > 150 ) ? ( uTotalH - 150 ) : 0;
	editorScrollable.GetGateway()->SetViewLTOriginInCanvas( POINT{ 0, (LONG)uBottom } );
	editorScrollable.SetWheelScrollLines( 3 );
	ptOriginBefore = editorScrollable.GetGateway()->GetViewLTOriginInCanvas();
	editorScrollable.GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_MOUSEWHEEL,
		MAKEWPARAM( 0, 120 ), MAKELPARAM( 330, 20 ), &bEat );
	PumpMessages();
	ptOriginAfter = editorScrollable.GetGateway()->GetViewLTOriginInCanvas();
	REG_CHECK( ( ptOriginAfter.y != ptOriginBefore.y )
		&& ( ( (unsigned int)( ptOriginAfter.y - ptOriginBefore.y ) == uLineH * 3 )
			|| ( (unsigned int)( ptOriginBefore.y - ptOriginAfter.y ) == uLineH * 3 ) ), "Scrollable" );
	return TRUE;
}

// an uncompressed 24-bpp bottom-up bitmap, all pixels black - just enough
// for GDI+ to load and report the exact size written here (rows padded to
// 4 bytes)
static BOOL WriteRegBmpFile( const TCHAR* szPath, unsigned int uWidth, unsigned int uHeight ) {
	unsigned int uRowBytes = uWidth * 3;
	unsigned int uRowPadded = ( uRowBytes + 3 ) & ~3;
	unsigned int uSizeBits = uRowPadded * uHeight;
	unsigned int uSizeFile = 54 + uSizeBits;
	unsigned char aryHeader[ 54 ];
	unsigned char aryBlack[ 3 ] = { 0, 0, 0 };
	unsigned int uIndex = 0;
	unsigned int uRow = 0;
	FILE* fp = NULL;

	if ( _tfopen_s( &fp, szPath, _T("wb") ) != 0 )
		return FALSE;
	memset( aryHeader, 0, sizeof(aryHeader) );
	aryHeader[ 0 ] = 'B';
	aryHeader[ 1 ] = 'M';
	*(unsigned int*)( aryHeader + 2 ) = uSizeFile;
	*(unsigned int*)( aryHeader + 10 ) = 54;
	*(unsigned int*)( aryHeader + 14 ) = 40;
	*(int*)( aryHeader + 18 ) = (int)uWidth;
	*(int*)( aryHeader + 22 ) = (int)uHeight;
	*(unsigned short*)( aryHeader + 26 ) = 1;
	*(unsigned short*)( aryHeader + 28 ) = 24;
	*(unsigned int*)( aryHeader + 34 ) = uSizeBits;
	fwrite( aryHeader, 1, sizeof(aryHeader), fp );
	for ( uRow = 0; uRow < uHeight; ++uRow ) {
		for ( uIndex = 0; uIndex < uWidth; ++uIndex )
			fwrite( aryBlack, 1, 3, fp );
		for ( uIndex = uRowBytes; uIndex < uRowPadded; ++uIndex )
			fputc( 0, fp );
	}
	fclose( fp );
	return TRUE;
}

// R23: the picture display cap. A 600x400 bitmap lays out as 240x160
// (width-bound proportional fit, height from the same integer arithmetic
// the object uses); a 50x30 bitmap keeps its natural size - the cap never
// upscales; the RAW size survives the JSON round trip untouched by the
// display clamp. The GIF twin shares _GetDisplayPicSize by code symmetry
// and stays guarded by R7/R11 (no oversized GIF asset to synthesize).
static BOOL TestCase_PicClamp() {
	unsigned int uExpectBigH = STUFFOBJ_PIC_MAX_DISPLAY_WIDTH * 400 / 600;
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	TCHAR szPathBig[ MAX_PATH ];
	TCHAR szPathSmall[ MAX_PATH ];
	std::string strJson;

	REG_CHECK( MakeImagePath( _T("Image\\reg_pic_big.bmp"), szPathBig, MAX_PATH ), "PicClamp" );
	REG_CHECK( MakeImagePath( _T("Image\\reg_pic_small.bmp"), szPathSmall, MAX_PATH ), "PicClamp" );
	REG_CHECK( WriteRegBmpFile( szPathBig, 600, 400 ), "PicClamp" );
	REG_CHECK( WriteRegBmpFile( szPathSmall, 50, 30 ), "PicClamp" );
	REG_CHECK( uExpectBigH == 160, "PicClamp" );   // the arithmetic this case pins

	// big: clamped to the cap, aspect kept
	pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "PicClamp" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathBig ) ), "PicClamp" );
	pGateway->DestroyPosObj( pPosObj );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uExpectBigH, "PicClamp" );
	REG_CHECK( ExportWholeDocument( pGateway, strJson ), "PicClamp" );
	REG_CHECK( ( strstr( strJson.c_str(), "\"rawwidth\": 600" ) != NULL ) || ( strstr( strJson.c_str(), "\"rawwidth\" : 600" ) != NULL ), "PicClamp" );
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "PicClamp" );
	delete pEditor;
	PumpMessages();

	// small: natural size, the cap never upscales
	pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "PicClamp" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathSmall ) ), "PicClamp" );
	pGateway->DestroyPosObj( pPosObj );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == 30, "PicClamp" );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R24: pictures flow INLINE (the reconnaissance finding that made inline
// emoji a free capability): "text + small picture + text" on a wide view
// is ONE line tall; on a view too narrow for the picture after the text,
// the picture takes its own line - the engine line-break default, locked
// here so the MsgBlock work can lean on it.
static BOOL TestCase_InlinePic() {
	unsigned int uH1 = 0;
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	TCHAR szPathSmall[ MAX_PATH ];
	TCHAR szPathTiny[ MAX_PATH ];

	REG_CHECK( MakeImagePath( _T("Image\\reg_pic_inline.bmp"), szPathSmall, MAX_PATH ), "InlinePic" );
	REG_CHECK( MakeImagePath( _T("Image\\reg_pic_tiny.bmp"), szPathTiny, MAX_PATH ), "InlinePic" );
	REG_CHECK( WriteRegBmpFile( szPathSmall, 40, 20 ), "InlinePic" );
	REG_CHECK( WriteRegBmpFile( szPathTiny, 10, 20 ), "InlinePic" );

	// one text line, for the reference height
	pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aaa") ), "InlinePic" );
	uH1 = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uH1 > 8, "InlinePic" );
	delete pEditor;
	PumpMessages();

	// wide view: text + picture + text share ONE line (the picture is
	// shorter than the text line, so the height stays the text height)
	pEditor = NewAttachedEditor( 10, 10, 400, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aaa") ), "InlinePic" );
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "InlinePic" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathSmall ) ), "InlinePic" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("bbb") ), "InlinePic" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetStuffObjCount() == 3, "InlinePic" );
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1, "InlinePic" );   // one line
	delete pEditor;
	PumpMessages();

	// narrow view: no room for the picture after "aaa" - it drops to its
	// own line, adding exactly its clamped height (20)
	pEditor = NewAttachedEditor( 10, 10, (int)MeasureTxtWidth( _T("aaa") ) + 2, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("aaa") ), "InlinePic" );
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "InlinePic" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathTiny ) ), "InlinePic" );
	pGateway->DestroyPosObj( pPosObj );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uH1 + 20, "InlinePic" );   // text line + picture line
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R25: keyboard focus switch hides the previous holder's visual caret.
// When editor B calls HoldKeyboardInputFocus, editor A (the previous
// keyboard owner) must stop blinking; when A takes it back, B must stop.
// Editor B is created WITHOUT a click (a click in its view would make the
// FocusEngine claim keyboard focus directly, bypassing the Gateway path
// this case pins). Without the fix, both carets blink simultaneously.
static BOOL TestCase_CaretFocusSwitch() {
	HMEditor* pEditorA = NULL;
	HMEditor* pEditorB = NULL;
	HMEditorGateway* pGwA = NULL;
	HMEditorGateway* pGwB = NULL;

	// A holds keyboard focus and has a caret (NewAttachedEditor clicks)
	pEditorA = NewAttachedEditor( 10, 10, 200, 100 );
	pGwA = pEditorA->GetGateway();
	pGwA->HoldKeyboardInputFocus();

	// B: attach without clicking, so keyboard focus stays with A
	pEditorB = new HMEditor();
	pEditorB->AttachWindow( g_hWndMain );
	pEditorB->Move( 220, 10, 200, 100 );
	pEditorB->GetGateway()->FlushPendingLayout();
	PumpMessages();
	pGwB = pEditorB->GetGateway();

	// B takes keyboard focus via the Gateway: A's caret must hide
	pGwB->HoldKeyboardInputFocus();
	REG_CHECK( !pGwA->IsPhyCaretVisible(), "CaretFocusSwitch" );

	// A takes focus back: B's caret must hide
	pGwA->HoldKeyboardInputFocus();
	REG_CHECK( !pGwB->IsPhyCaretVisible(), "CaretFocusSwitch" );

	delete pEditorB;
	PumpMessages();
	delete pEditorA;
	PumpMessages();
	return TRUE;
}

// R26: read-only gate (Gateway::SetReadOnly). While read-only, keyboard
// input stops at the message sink - WM_CHAR and WM_KEYDOWN never reach the
// WMPs, so typing, BACKSPACE and the Ctrl+V / Ctrl+X key paths cannot
// change the document - while selection + copy and host-side inserts
// through the Gateway (the "append" path the Demo uses for its display
// area) keep working; clearing read-only makes typing work again. Slice 2:
// read-only has no caret at all - entering it drops the current one at
// once, a click raises none. Slice 3: commands execute but are not cached
// while read-only. Slice 4: the drop target refuses while read-only.
static BOOL TestCase_ReadOnlyGate() {
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	const StuffObjBase* pStuffObjHit = NULL;
	unsigned int uCount = 0;
	ULONG dwEffect = DROPEFFECT_COPY;
	POINTL ptlZero = { 0, 0 };
	std::basic_string< TCHAR > tstrText;

	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();
	REG_CHECK( !pGateway->IsReadOnly(), "ReadOnlyGate" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abc") ), "ReadOnlyGate" );
	REG_CHECK( CountTextChars( pGateway ) == 3, "ReadOnlyGate" );
	REG_CHECK( pGateway->GetCurCaretHitTestStuffObj( &pStuffObjHit ), "ReadOnlyGate" );   // a caret exists before

	// 1) read-only on: a char and a BACKSPACE are dropped at the sink
	pGateway->SetReadOnly( TRUE );
	REG_CHECK( pGateway->IsReadOnly(), "ReadOnlyGate" );
	SendChar( pEditor, _T('x') );
	SendKeyDown( pEditor, VK_BACK );
	PumpMessages();
	REG_CHECK( CountTextChars( pGateway ) == 3, "ReadOnlyGate" );

	// 1b) entering read-only dropped the caret at once, and a click in
	//     read-only raises none (the pick engine still receives the click)
	REG_CHECK( !pGateway->GetCurCaretHitTestStuffObj( &pStuffObjHit ), "ReadOnlyGate" );
	REG_CHECK( !pGateway->IsPhyCaretVisible(), "ReadOnlyGate" );
	ClickInView( pEditor, 10 + 1, 10 + 4 );
	REG_CHECK( !pGateway->CreateCurCaretPosObj( &pPosObj ), "ReadOnlyGate" );
	REG_CHECK( !pGateway->IsPhyCaretVisible(), "ReadOnlyGate" );

	// 1c) the drop target refuses while read-only, before it even looks at
	//     the data object (so a NULL one is safe here)
	pGateway->GetDropTarget()->DragEnter( NULL, 0, ptlZero, &dwEffect );
	REG_CHECK( dwEffect == DROPEFFECT_NONE, "ReadOnlyGate" );
	dwEffect = DROPEFFECT_COPY;
	pGateway->GetDropTarget()->DragOver( 0, ptlZero, &dwEffect );
	REG_CHECK( dwEffect == DROPEFFECT_NONE, "ReadOnlyGate" );

	// 2) host-side append without a caret (the Demo's message path) works
	uCount = pGateway->GetStuffObjCount();
	CPosObjStone posEnd( uCount - 1, CPosObjStone::ESIDETYPE_RIGHT );   // the index is only known here
	REG_CHECK( pGateway->InsertRawTxtData( &posEnd, g_uFontId, RGB( 0, 0, 0 ), _T("d") ), "ReadOnlyGate" );
	REG_CHECK( CountTextChars( pGateway ) == 4, "ReadOnlyGate" );
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 0, "ReadOnlyGate" );   // slice 3: executed but not cached

	// 3) selection + copy through the Gateway still work (copy, not cut)
	pGateway->PickAll();
	pGateway->DoCopy();
	REG_CHECK( ReadClipboardText( tstrText ), "ReadOnlyGate" );
	REG_CHECK( tstrText == _T("abcd"), "ReadOnlyGate" );
	REG_CHECK( CountTextChars( pGateway ) == 4, "ReadOnlyGate" );

	// 4) read-only off: a click places the caret at the document start and
	//    typing works again
	pGateway->SetReadOnly( FALSE );
	REG_CHECK( !pGateway->IsReadOnly(), "ReadOnlyGate" );
	ClickInView( pEditor, 10 + 1, 10 + 4 );
	SendChar( pEditor, _T('z') );
	PumpMessages();
	REG_CHECK( CountTextChars( pGateway ) == 5, "ReadOnlyGate" );
	REG_CHECK( pGateway->GetCanUndoCmdCount() == 1, "ReadOnlyGate" );   // slice 3: cached again once writable

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// pixel probe: render the editor view into a memory DC through the regular
// UpdateView path (the canvas blit, no screen) and count the pixels that
// differ from the canvas background colour inside rcProbe (window-client
// coordinates). Pins that an area an object vacated is really painted back
// to the background. prcInk (optional) receives the bounding box of the ink
// found; puSoft (optional) the number of ink pixels that are neither the
// background nor exactly the text colour clrTxt - the antialiased fringe a
// 1-bit (raster font / no-smoothing) rendering does not have at all. The
// phy caret is hidden while rendering - the UPDATERECT2VIEW_END hook paints
// a visible caret onto whatever DC is passed to UpdateView, and a caret
// object recreated by a structural change comes back visible even if the
// host had hidden it before (its visibility lives on the HMPhyCaret
// object) - and restored afterwards.
static unsigned int CountInkPixels( HMEditor* pEditor, const RECT& rcView, const RECT& rcProbe, RECT* prcInk = NULL, unsigned int* puSoft = NULL, COLORREF clrTxt = RGB(0,0,0) ) {
	HMEditorGateway* pGateway = NULL;
	HDC hScreenDC = NULL;
	HDC hMemDC = NULL;
	HBITMAP hBmp = NULL;
	HBITMAP hBmpOld = NULL;
	HBRUSH hBrush = NULL;
	RECT rcClient = { 0, 0, 640, 480 };
	COLORREF clrBK = 0;
	COLORREF clr = 0;
	BOOL bCaretVisible = FALSE;
	int x = 0;
	int y = 0;
	unsigned int uInk = 0;
	unsigned int uSoft = 0;

	if ( prcInk ) {
		prcInk->left = rcProbe.right;
		prcInk->top = rcProbe.bottom;
		prcInk->right = rcProbe.left;
		prcInk->bottom = rcProbe.top;
	}
	if ( puSoft )
		*puSoft = 0;
	pGateway = pEditor->GetGateway();
	bCaretVisible = pGateway->IsPhyCaretVisible();
	pGateway->SetPhyCaretVisible( FALSE );
	hScreenDC = ::GetDC( g_hWndMain );
	hMemDC = ::CreateCompatibleDC( hScreenDC );
	hBmp = ::CreateCompatibleBitmap( hScreenDC, rcClient.right, rcClient.bottom );
	hBmpOld = (HBITMAP)::SelectObject( hMemDC, hBmp );
	clrBK = pGateway->GetCanvas()->GetBkColor();
	hBrush = ::CreateSolidBrush( clrBK );
	::FillRect( hMemDC, &rcClient, hBrush );
	pEditor->UpdateView( hMemDC, rcView );
	pGateway->SetPhyCaretVisible( bCaretVisible );
	for ( y = rcProbe.top; y < rcProbe.bottom; ++y ) {
		for ( x = rcProbe.left; x < rcProbe.right; ++x ) {
			clr = ::GetPixel( hMemDC, x, y );
			if ( clr != clrBK ) {
				++uInk;
				if ( clr != clrTxt )
					++uSoft;
				if ( prcInk ) {
					if ( x < prcInk->left ) prcInk->left = x;
					if ( y < prcInk->top ) prcInk->top = y;
					if ( x + 1 > prcInk->right ) prcInk->right = x + 1;
					if ( y + 1 > prcInk->bottom ) prcInk->bottom = y + 1;
				}
			}
		}
	}
	if ( puSoft )
		*puSoft = uSoft;
	::SelectObject( hMemDC, hBmpOld );
	::DeleteObject( hBmp );
	::DeleteObject( hBrush );
	::DeleteDC( hMemDC );
	::ReleaseDC( g_hWndMain, hScreenDC );
	return uInk;
}

// visual evidence for the pixel cases (doc/AI_AGENT_WINDOWS_VM_LOOP.md
// section 8): renders rcView of an editor the way CountInkPixels does and
// writes it as a 32-bpp BMP when the environment variable
// HMEDITOR_REGRESS_DUMP names an output directory; inert otherwise, so a
// normal gate run writes nothing. The BMPs are meant for eyes (zoom them on
// the Mac side), never for assertions.
static void SaveProbeBmp( const char* szName, HMEditor* pEditor, const RECT& rcView ) {
	char szDir[ MAX_PATH ];
	char szPath[ MAX_PATH ];
	HMEditorGateway* pGateway = NULL;
	HDC hScreenDC = NULL;
	HDC hMemDC = NULL;
	HDC hDibDC = NULL;
	HBITMAP hBmp = NULL;
	HBITMAP hBmpOld = NULL;
	HBITMAP hDib = NULL;
	HBITMAP hDibOld = NULL;
	HBRUSH hBrush = NULL;
	BITMAPINFO bi;
	BITMAPFILEHEADER bfh;
	BITMAPINFOHEADER bih;
	void* pBits = NULL;
	FILE* f = NULL;
	RECT rcClient = { 0, 0, 640, 480 };
	BOOL bCaretVisible = FALSE;
	int nW = 0;
	int nH = 0;

	if ( ::GetEnvironmentVariableA( "HMEDITOR_REGRESS_DUMP", szDir, MAX_PATH ) == 0 )
		return;
	nW = rcView.right - rcView.left;
	nH = rcView.bottom - rcView.top;
	memset( &bi, 0, sizeof( bi ) );
	bi.bmiHeader.biSize = sizeof( BITMAPINFOHEADER );
	bi.bmiHeader.biWidth = nW;
	bi.bmiHeader.biHeight = -nH;   // top-down
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	hScreenDC = ::GetDC( g_hWndMain );
	hMemDC = ::CreateCompatibleDC( hScreenDC );
	hBmp = ::CreateCompatibleBitmap( hScreenDC, rcClient.right, rcClient.bottom );
	hBmpOld = (HBITMAP)::SelectObject( hMemDC, hBmp );
	hDib = ::CreateDIBSection( hScreenDC, &bi, DIB_RGB_COLORS, &pBits, NULL, 0 );
	hDibDC = ::CreateCompatibleDC( hScreenDC );
	hDibOld = (HBITMAP)::SelectObject( hDibDC, hDib );
	pGateway = pEditor->GetGateway();
	hBrush = ::CreateSolidBrush( pGateway->GetCanvas()->GetBkColor() );
	::FillRect( hMemDC, &rcClient, hBrush );
	bCaretVisible = pGateway->IsPhyCaretVisible();
	pGateway->SetPhyCaretVisible( FALSE );
	pEditor->UpdateView( hMemDC, rcView );
	pGateway->SetPhyCaretVisible( bCaretVisible );
	::BitBlt( hDibDC, 0, 0, nW, nH, hMemDC, rcView.left, rcView.top, SRCCOPY );
	GdiFlush();
	sprintf_s( szPath, MAX_PATH, "%s\\%s.bmp", szDir, szName );
	f = fopen( szPath, "wb" );
	if ( f && pBits ) {
		memset( &bfh, 0, sizeof( bfh ) );
		memset( &bih, 0, sizeof( bih ) );
		bfh.bfType = 0x4D42;
		bfh.bfOffBits = sizeof( bfh ) + sizeof( bih );
		bfh.bfSize = bfh.bfOffBits + (DWORD)( nW * nH * 4 );
		bih.biSize = sizeof( bih );
		bih.biWidth = nW;
		bih.biHeight = -nH;
		bih.biPlanes = 1;
		bih.biBitCount = 32;
		bih.biSizeImage = (DWORD)( nW * nH * 4 );
		fwrite( &bfh, sizeof( bfh ), 1, f );
		fwrite( &bih, sizeof( bih ), 1, f );
		fwrite( pBits, (size_t)( nW * nH * 4 ), 1, f );
	}
	if ( f )
		fclose( f );
	::SelectObject( hDibDC, hDibOld );
	::DeleteObject( hDib );
	::DeleteDC( hDibDC );
	::SelectObject( hMemDC, hBmpOld );
	::DeleteObject( hBmp );
	::DeleteObject( hBrush );
	::DeleteDC( hMemDC );
	::ReleaseDC( g_hWndMain, hScreenDC );
}

// R27: background residue (the one doc/Design.md open item marked
// "unverified"). When an object is deleted, everything behind it on the
// line shifts left and the area it vacated must be painted back to the
// canvas background - not left with stale ink. Three scenarios, each
// first proving there WAS ink in the probed region: (A) a character
// deleted inside a run, (B) a picture deleted at the line start, (C) the
// whole content erased with ClearAllContent.
static BOOL TestCase_EraseResidue() {
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	TCHAR szPathBmp[ MAX_PATH ];
	unsigned int uWabcdef = 0;
	unsigned int uWabcef = 0;
	unsigned int uWabc = 0;
	unsigned int uInk = 0;
	RECT rcView = { 10, 10, 310, 160 };
	RECT rcProbe = { 0, 0, 0, 0 };
	RECT rcInk = { 0, 0, 0, 0 };

	uWabcdef = MeasureTxtWidth( _T("abcdef") );
	uWabcef = MeasureTxtWidth( _T("abcef") );
	uWabc = MeasureTxtWidth( _T("abc") );
	REG_CHECK( uWabcdef > uWabcef && uWabcef > uWabc, "EraseResidue" );

	// A) a character deleted inside a run: the strip the text vacated at the
	//    right end of the line must be blank again
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abcdef") ), "EraseResidue" );
	rcProbe.left = 10 + (int)uWabcef + 2;      // the "f" used to end here before it moved left
	rcProbe.right = 10 + (int)uWabcdef + 2;
	rcProbe.top = 10;
	rcProbe.bottom = 10 + 30;
	REG_CHECK( CountInkPixels( pEditor, rcView, rcProbe ) > 0, "EraseResidue" );
	ClickInView( pEditor, 10 + (int)uWabc + 1, 10 + 4 );   // caret after "abc"
	SendKeyDown( pEditor, VK_DELETE );                      // "abcef"
	PumpMessages();
	REG_CHECK( CountTextChars( pGateway ) == 5, "EraseResidue" );
	uInk = CountInkPixels( pEditor, rcView, rcProbe );
	if ( uInk )
		printf( "HMEditor: REGRESS detail EraseResidue A: %u stale pixels right of the text end\n", uInk );
	REG_CHECK( uInk == 0, "EraseResidue" );
	rcProbe.left = 10;
	rcProbe.right = 10 + (int)uWabcef;
	REG_CHECK( CountInkPixels( pEditor, rcView, rcProbe ) > 0, "EraseResidue" );   // the remaining text still renders
	delete pEditor;
	PumpMessages();

	// B) a picture deleted right after the text: everything right of the
	//    surviving "abc" must be blank again (the picture is 240 px wide)
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();
	REG_CHECK( MakeImagePath( _T("Image\\7cpt.bMp"), szPathBmp, MAX_PATH ), "EraseResidue" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abc") ), "EraseResidue" );
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "EraseResidue" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathBmp ) ), "EraseResidue" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "EraseResidue" );
	rcProbe.left = 10 + (int)uWabc + 4;
	rcProbe.right = 10 + 300;
	rcProbe.top = 10;
	rcProbe.bottom = 10 + 150;
	REG_CHECK( CountInkPixels( pEditor, rcView, rcProbe ) > 0, "EraseResidue" );   // the picture is there
	ClickInView( pEditor, 10 + (int)uWabc + 1, 10 + 4 );   // caret between "abc" and the picture
	SendKeyDown( pEditor, VK_DELETE );                      // picture gone
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "EraseResidue" );
	uInk = CountInkPixels( pEditor, rcView, rcProbe );
	if ( uInk )
		printf( "HMEditor: REGRESS detail EraseResidue B: %u stale pixels right of the text\n", uInk );
	REG_CHECK( uInk == 0, "EraseResidue" );
	delete pEditor;
	PumpMessages();

	// C) the whole content erased through ClearAllContent: the view is blank
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("hello world") ), "EraseResidue" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("\r\nsecond line") ), "EraseResidue" );
	rcProbe = rcView;
	REG_CHECK( CountInkPixels( pEditor, rcView, rcProbe ) > 0, "EraseResidue" );
	pGateway->ClearAllContent();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "EraseResidue" );
	uInk = CountInkPixels( pEditor, rcView, rcProbe, &rcInk );
	if ( uInk )
		printf( "HMEditor: REGRESS detail EraseResidue C: %u stale pixels after ClearAllContent, bbox (%d,%d)-(%d,%d)\n",
			uInk, rcInk.left, rcInk.top, rcInk.right, rcInk.bottom );
	REG_CHECK( uInk == 0, "EraseResidue" );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R28: kinsoku, the CJK line-breaking rules Design.md deferred. (A) the
// line-start rule: a closing punctuation that would open the next line
// pushes the character before it down - the full-width comma never sits at
// the start of line 2. (B) the line-end rule: an opening punctuation is
// never left at the end of a line - the full-width left parenthesis takes
// the content after it down. Both are pinned with the pixel probe: the
// cell the punctuation (or the pushed character) would have occupied on
// line 1 is blank, the line count is right and line 2 carries the pushed
// content.
static BOOL TestCase_Kinsoku() {
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	std::basic_string< TCHAR > tstrText;
	unsigned int uLineH = 0;          // height of one line
	unsigned int uCharsPerLine = 0;   // how many CJK cells fit on a line
	unsigned int uWC = 0;             // width of one CJK cell
	unsigned int uK = 0;
	unsigned int uInk = 0;
	BOOL bOK = TRUE;
	RECT rcView = { 10, 10, 310, 160 };
	RECT rcProbe = { 0, 0, 0, 0 };
	const TCHAR chYi = (TCHAR)0x4E00;      // a CJK ideograph: a full cell of ink
	const TCHAR chComma = (TCHAR)0xFF0C;   // full-width comma: closing punctuation
	const TCHAR chParen = (TCHAR)0xFF08;   // full-width left parenthesis: opening punctuation
	const TCHAR chQi = (TCHAR)0x4E03;      // content after the parenthesis

	// self-calibration: the cell width, and how many cells a 300-wide
	// editor keeps on one line (grow the run until the height doubles)
	uWC = MeasureTxtWidth( std::basic_string< TCHAR >( 1, chYi ) );
	REG_CHECK( uWC > 0, "Kinsoku" );
	for ( uK = 1; uK < 24; ++uK ) {
		pEditor = NewAttachedEditor( 10, 10, 300, 150 );
		pGateway = pEditor->GetGateway();
		bOK = InsertTextAtCaret( pGateway, std::basic_string< TCHAR >( uK, chYi ).c_str() );
		pGateway->FlushPendingLayout();
		if ( uLineH == 0 )
			uLineH = pGateway->GetCurAllStuffObjTotalHeight();
		if ( bOK && ( pGateway->GetCurAllStuffObjTotalHeight() == uLineH ) )
			uCharsPerLine = uK;
		delete pEditor;
		PumpMessages();
		REG_CHECK( bOK, "Kinsoku" );
		if ( uCharsPerLine != uK )
			break;
	}
	REG_CHECK( uCharsPerLine >= 3, "Kinsoku" );   // room to push a character down and still see it

	// A) K cells + comma + two cells: line 1 holds K-1 cells (the last one is
	//    pushed down with the comma), line 2 is "cell comma cell"
	tstrText.assign( uCharsPerLine, chYi );
	tstrText += chComma;
	tstrText += chQi;
	tstrText += chYi;
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, tstrText.c_str() ), "Kinsoku" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uLineH * 2, "Kinsoku" );
	rcProbe.left = 10;
	rcProbe.right = 10 + (int)uWC;
	rcProbe.top = 10;
	rcProbe.bottom = 10 + (int)uLineH;
	REG_CHECK( CountInkPixels( pEditor, rcView, rcProbe ) > 0, "Kinsoku" );   // line 1 has text
	rcProbe.left = 10 + (int)( uCharsPerLine - 1 ) * (int)uWC;               // the pushed cell: blank now
	rcProbe.right = 10 + (int)uCharsPerLine * (int)uWC;
	uInk = CountInkPixels( pEditor, rcView, rcProbe );
	if ( uInk )
		printf( "HMEditor: REGRESS detail Kinsoku A: %u pixels in the pushed cell of line 1\n", uInk );
	REG_CHECK( uInk == 0, "Kinsoku" );
	rcProbe.left = 10;                                                        // line 2: the pushed cell, then the comma
	rcProbe.right = 10 + (int)uWC * 2;
	rcProbe.top = 10 + (int)uLineH;
	rcProbe.bottom = 10 + (int)uLineH * 2;
	REG_CHECK( CountInkPixels( pEditor, rcView, rcProbe ) > 0, "Kinsoku" );
	delete pEditor;
	PumpMessages();

	// B) K-1 cells + "(" + two cells: without the rule the parenthesis would
	//    complete line 1; with it, line 1 holds K-1 cells and line 2 is "( cell cell"
	tstrText.assign( uCharsPerLine - 1, chYi );
	tstrText += chParen;
	tstrText += chQi;
	tstrText += chYi;
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, tstrText.c_str() ), "Kinsoku" );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uLineH * 2, "Kinsoku" );
	rcProbe.left = 10 + (int)( uCharsPerLine - 1 ) * (int)uWC;               // where "(" would have sat: blank
	rcProbe.right = 10 + (int)uCharsPerLine * (int)uWC;
	rcProbe.top = 10;
	rcProbe.bottom = 10 + (int)uLineH;
	uInk = CountInkPixels( pEditor, rcView, rcProbe );
	if ( uInk )
		printf( "HMEditor: REGRESS detail Kinsoku B: %u pixels in the line-1 cell after the text\n", uInk );
	REG_CHECK( uInk == 0, "Kinsoku" );
	rcProbe.left = 10;                                                        // line 2: "(" then the content
	rcProbe.right = 10 + (int)uWC * 2;
	rcProbe.top = 10 + (int)uLineH;
	rcProbe.bottom = 10 + (int)uLineH * 2;
	REG_CHECK( CountInkPixels( pEditor, rcView, rcProbe ) > 0, "Kinsoku" );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

// ---------------------------------------------------------------------------
// CStuffObjProbeChip: the smallest atomic custom object, deriving straight
// from StuffObjBase the way the Demo's mention chip does. It draws a plain
// magenta box of a fixed size, reports itself clickable and counts the
// clicks it receives through _OnWndMsg. It relies on nothing but the base
// contract: no caret / pos-object overrides (the engine synthesizes the
// Stone positions), no layout-engine access (its own rect comes from
// _GetRect). R29 pins what the engine gives such an object for free.
// ---------------------------------------------------------------------------
#define STUFFOBJTYPE_PROBECHIP (9001)
#define PROBECHIP_CLR RGB( 255, 0, 255 )

class CStuffObjProbeChip : public StuffObjBase {
public:
	CStuffObjProbeChip( unsigned int uWidth, unsigned int uHeight, unsigned int uZoomScale = ZOOMSCALE_RAW, BOOL bExportable = FALSE );
	virtual ~CStuffObjProbeChip();
	// the JSON side of the contract (R31): an exportable chip writes its node
	// through Accept and is rebuilt by the factory registered on the receiving editor
	static BOOL CreateProbeChip( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson );
	static void ResetClickCount() { s_uClickCount = 0; }
	static unsigned int GetClickCount() { return s_uClickCount; }
	// interface
public:
	virtual unsigned int GetHeight();
	virtual unsigned int GetLength();
	virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE );
	virtual unsigned int GetType() const { return STUFFOBJTYPE_PROBECHIP; }
	virtual unsigned int GetZoomScale() { return m_uZoomScaleCur; }
	virtual BOOL IsSupportClickPick() { return TRUE; }
	virtual BOOL IsJsonExportable() const { return m_bExportable; }
	virtual void Accept( CDataExportJson* pDataExport ) const;
	virtual BOOL CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const;
	virtual void _ReleaseSpace();
protected:
	virtual void _DeleteLocationMetaData( void* pMetaData );
	virtual BOOL _CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData );
	virtual void _MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged );
	virtual void _ClearPickDistrict();
	virtual void _SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot );
	virtual void _SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot );
	virtual void _OnWndMsg( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot );
	virtual BOOL _IsNeedMoreSpace( unsigned int& uSpaceNeed );
	virtual HCURSOR _GetHCursor() { return ::LoadCursor( NULL, IDC_HAND ); }
private:
	BOOL _IsPointInside( HMEditorRoot* pEditorRoot, const POINT& ptInClient );
private:
	unsigned int m_uWidth;
	unsigned int m_uHeight;
	unsigned int m_uLengthCur;      // what the layout gave: the full width, or the line width when wider than a fresh line
	unsigned int m_uZoomScaleCur;
	BOOL m_bSelected;
	BOOL m_bLBtnDown;
	BOOL m_bExportable;
	static unsigned int s_uClickCount;
};

unsigned int CStuffObjProbeChip::s_uClickCount = 0;

CStuffObjProbeChip::CStuffObjProbeChip( unsigned int uWidth, unsigned int uHeight, unsigned int uZoomScale, BOOL bExportable )
: m_uWidth( uWidth )
, m_uHeight( uHeight )
, m_uLengthCur( 0 )
, m_uZoomScaleCur( uZoomScale )
, m_bSelected( FALSE )
, m_bLBtnDown( FALSE )
, m_bExportable( bExportable ) {
}

CStuffObjProbeChip::~CStuffObjProbeChip() {}

unsigned int CStuffObjProbeChip::GetHeight() {
	return max( 1, m_uHeight * m_uZoomScaleCur / ZOOMSCALE_RAW );
}

unsigned int CStuffObjProbeChip::GetLength() {
	unsigned int uWidth = m_uWidth * m_uZoomScaleCur / ZOOMSCALE_RAW;
	if ( m_uLengthCur == 0 )
		return uWidth;
	return m_uLengthCur;
}

BOOL CStuffObjProbeChip::CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObjBegin || !pPosObjEnd || !pEditorRoot || !ppStuffObjClone ) {
		return FALSE;
	}
	if ( !IsInRange( pPosObjBegin, pPosObjEnd, pEditorRoot ) )
		return FALSE;
	*ppStuffObjClone = new CStuffObjProbeChip( m_uWidth, m_uHeight, m_uZoomScaleCur, m_bExportable );
	return TRUE;
}

// the export side: only an exportable chip writes its node, and only when the
// export range covers it (the built-ins check IsInRange the same way)
void CStuffObjProbeChip::Accept( CDataExportJson* pDataExport ) const {
	Json::Value nodeChip;
	Json::Value nodeData;

	if ( !m_bExportable || !pDataExport || !pDataExport->m_pPosObjForward || !pDataExport->m_pPosObjBackward )
		return;
	if ( !IsInRange( pDataExport->m_pPosObjForward, pDataExport->m_pPosObjBackward, pDataExport->m_pEditorRoot ) )
		return;
	nodeData[ "w" ] = m_uWidth;
	nodeData[ "h" ] = m_uHeight;
	nodeChip[ "type" ] = "probechip";
	nodeChip[ "data" ] = nodeData;
	pDataExport->GetDatasNode().append( nodeChip );
}

// the import side: the factory the receiving editor has registered for the
// type string; it reads the data node the way the built-in factories do
BOOL CStuffObjProbeChip::CreateProbeChip( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson ) {
	const Json::Value* pjsonData = NULL;
	unsigned int uW = 0;
	unsigned int uH = 0;

	if ( !valData.isObject() || !ppStuffObjNew || !pDataImportJson )
		return FALSE;
	if ( !valData[ "type" ].isString() || ( valData[ "type" ].asString() != "probechip" ) )
		return FALSE;
	pjsonData = &valData[ "data" ];
	if ( !pjsonData->isObject() || !( *pjsonData )[ "w" ].isInt() || !( *pjsonData )[ "h" ].isInt() )
		return FALSE;
	uW = ( unsigned int )( *pjsonData )[ "w" ].asInt();
	uH = ( unsigned int )( *pjsonData )[ "h" ].asInt();
	if ( ( uW == 0 ) || ( uH == 0 ) )
		return FALSE;
	*ppStuffObjNew = new CStuffObjProbeChip( uW, uH, ZOOMSCALE_RAW, TRUE );
	return TRUE;
}

void CStuffObjProbeChip::Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View ) {
	RECT rcInCanvas;
	COLORREF clr = m_bSelected ? pEditorRoot->m_pEditorCfgParam->GetClrTxtSelBk() : PROBECHIP_CLR;

	if ( !pEditorRoot || !pEditorCanvas || ( m_containerSLInfo.size() != 1 ) )
		return;
	if ( !_GetRect( pEditorRoot->m_pEditorLayoutEngine, m_containerSLInfo[ 0 ], rcInCanvas ) )
		return;
	pEditorCanvas->FillRect( rcInCanvas, clr, bUpdate2View );
}

void CStuffObjProbeChip::_DeleteLocationMetaData( void* pMetaData ) {
	// the chip allocates no per-line metadata
}

BOOL CStuffObjProbeChip::_CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData ) {
	unsigned int uWidth = m_uWidth * m_uZoomScaleCur / ZOOMSCALE_RAW;

	// whole or nothing: the dance moves the chip to a new line through
	// _IsNeedNewCanvasLine before calling this, so here it either fits or
	// the line is fresh; a chip wider than a fresh line takes the line (clipped)
	m_uLengthCur = ( uWidth <= uSpaceOffer ) ? uWidth : uSpaceOffer;
	uSpaceEat = m_uLengthCur;
	*ppMetaData = NULL;
	return TRUE;
}

void CStuffObjProbeChip::_MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged ) {
	// IsInRange is the exported containment test (HMEditorData::GetStuffObjIndex,
	// which the DLL-internal objects use for this, is not exported)
	if ( !IsInRange( pPosObjForward, pPosObjBackward, pEditorRoot ) ) {
		_ClearPickDistrict();
		return;
	}
	bStateChanged = m_bSelected ? FALSE : TRUE;
	m_bSelected = TRUE;
}

void CStuffObjProbeChip::_ClearPickDistrict() {
	m_bSelected = FALSE;
}

void CStuffObjProbeChip::_SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot ) {
	m_uZoomScaleCur = uZoomScale;
}

void CStuffObjProbeChip::_SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot ) {
	// a chip has no text attributes
}

void CStuffObjProbeChip::_ReleaseSpace() {
	StuffObjBase::_ReleaseSpace();
	m_uLengthCur = 0;
	m_bSelected = FALSE;
}

BOOL CStuffObjProbeChip::_IsNeedMoreSpace( unsigned int& uSpaceNeed ) {
	unsigned int uWidth = m_uWidth * m_uZoomScaleCur / ZOOMSCALE_RAW;

	if ( m_uLengthCur == 0 ) {
		uSpaceNeed = uWidth;
		return TRUE;
	}
	return FALSE;
}

BOOL CStuffObjProbeChip::_IsPointInside( HMEditorRoot* pEditorRoot, const POINT& ptInClient ) {
	POINT ptInCanvas;
	RECT rcInCanvas;
	RECT rcViewInWnd;
	HMEditorCanvas* pEditorCanvas = NULL;

	if ( m_containerSLInfo.size() != 1 )
		return FALSE;
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) )
		return FALSE;
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return FALSE;
	if ( !_GetRect( pEditorRoot->m_pEditorLayoutEngine, m_containerSLInfo[ 0 ], rcInCanvas ) )
		return FALSE;
	return ::PtInRect( &rcInCanvas, ptInCanvas );
}

void CStuffObjProbeChip::_OnWndMsg( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot ) {
	POINT ptInClient;

	if ( !pWndMsg || !pEditorRoot )
		return;
	ptInClient.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptInClient.y = GET_Y_LPARAM( pWndMsg->m_lParam );
	switch ( pWndMsg->m_message ) {
	case WM_LBUTTONDOWN:
		m_bLBtnDown = _IsPointInside( pEditorRoot, ptInClient );
		break;
	case WM_LBUTTONUP:
		if ( m_bLBtnDown && _IsPointInside( pEditorRoot, ptInClient ) )
			++s_uClickCount;
		m_bLBtnDown = FALSE;
		break;
	default:
		break;
	}
}

// R29: the contract an atomic custom object gets from the engine for free
// (CStuffObjProbeChip derives straight from StuffObjBase, like the Demo's
// mention chip): a click on it reaches its _OnWndMsg and picks it whole; the
// caret can only sit before or after it (a Stone position), never inside;
// one BACKSPACE removes it whole; undo brings it back.
static BOOL TestCase_AtomicObject() {
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	const PosObjBase* pPosObjFwd = NULL;
	const PosObjBase* pPosObjBwd = NULL;
	unsigned int uWabc = 0;

	uWabc = MeasureTxtWidth( _T("abc") );
	REG_CHECK( uWabc > 0, "AtomicObject" );
	CStuffObjProbeChip::ResetClickCount();
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abc") ), "AtomicObject" );
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "AtomicObject" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjProbeChip( 40, 20 ) ), "AtomicObject" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "AtomicObject" );   // [txt][chip]
	pGateway->FlushPendingLayout();

	// 1) a click on the chip reaches the object and picks it whole
	ClickInView( pEditor, 10 + (int)uWabc + 20, 10 + 10 );
	REG_CHECK( CStuffObjProbeChip::GetClickCount() == 1, "AtomicObject" );
	REG_CHECK( pGateway->GetPickRange( &pPosObjFwd, &pPosObjBwd ), "AtomicObject" );

	// 2) a click right of the chip leaves a Stone position after it; one
	//    BACKSPACE removes the chip whole, the text stays
	ClickInView( pEditor, 10 + (int)uWabc + 40 + 6, 10 + 10 );
	REG_CHECK( CStuffObjProbeChip::GetClickCount() == 1, "AtomicObject" );   // outside the chip: no click
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "AtomicObject" );
	REG_CHECK( pPosObj->GetType() == POSOBJTYPE_STONE, "AtomicObject" );
	pGateway->DestroyPosObj( pPosObj );
	SendKeyDown( pEditor, VK_BACK );
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 1, "AtomicObject" );
	REG_CHECK( CollectText( pGateway ) == _T("abc"), "AtomicObject" );

	// 3) undo brings the chip back
	pGateway->DoUndoCmd();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "AtomicObject" );

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R30: dragging a selection that holds a custom object must not move it.
// The drag data is the JSON export, which carries the built-in types only;
// the move used to delete the picked objects first and re-insert nothing
// for the chip at the drop - a selected @mention chip vanished as soon as
// the mouse moved a pixel between press and release. Now such a range is
// not movable at all: the drag gesture leaves the document and the undo
// cache untouched and the selection in place.
static BOOL TestCase_DragGuard() {
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	const PosObjBase* pPosObjFwd = NULL;
	const PosObjBase* pPosObjBwd = NULL;
	unsigned int uWabc = 0;
	unsigned int uUndoBefore = 0;
	BOOL bEat = FALSE;
	LPARAM lParamDown = 0;
	LPARAM lParamMove = 0;

	uWabc = MeasureTxtWidth( _T("abc") );
	REG_CHECK( uWabc > 0, "DragGuard" );
	CStuffObjProbeChip::ResetClickCount();
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abc") ), "DragGuard" );
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "DragGuard" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjProbeChip( 40, 20 ) ), "DragGuard" );
	pGateway->DestroyPosObj( pPosObj );
	pGateway->FlushPendingLayout();
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "DragGuard" );

	// the selection spans text + chip
	pGateway->PickAll();
	REG_CHECK( pGateway->GetPickRange( &pPosObjFwd, &pPosObjBwd ), "DragGuard" );
	uUndoBefore = pGateway->GetCanUndoCmdCount();

	// the drag gesture: press on the (selected) chip, move out of it, release
	// (a press and release both inside the chip is a click by the chip's own
	// definition, so the release point leaves the chip)
	lParamDown = MAKELPARAM( 10 + (int)uWabc + 20, 10 + 10 );
	lParamMove = MAKELPARAM( 10 + (int)uWabc + 60, 10 + 10 );
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_LBUTTONDOWN, MK_LBUTTON, lParamDown, &bEat );
	PumpMessages();
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_MOUSEMOVE, MK_LBUTTON, lParamMove, &bEat );   // arms the move
	PumpMessages();
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_MOUSEMOVE, MK_LBUTTON, lParamMove, &bEat );   // reaches the move state
	PumpMessages();
	pEditor->GetWndMsgSink()->OnWndMsg( g_hWndMain, WM_LBUTTONUP, 0, lParamMove, &bEat );
	PumpMessages();

	REG_CHECK( pGateway->GetStuffObjCount() == 2, "DragGuard" );               // nothing deleted
	REG_CHECK( pGateway->GetCanUndoCmdCount() == uUndoBefore, "DragGuard" );   // no delete command ran
	REG_CHECK( CollectText( pGateway ) == _T("abc"), "DragGuard" );
	REG_CHECK( CStuffObjProbeChip::GetClickCount() == 0, "DragGuard" );        // a drag is not a click

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// scan callback: counts the probe chips and text segments of a document and
// records the chip's exportability
struct RoundTripScan {
	unsigned int uChips;
	unsigned int uTxtSegs;
	BOOL bChipExportable;
};

static BOOL ScanRoundTrip( const StuffObjBase* pStuffObj, void* pParam ) {
	RoundTripScan* pScan = ( RoundTripScan* )pParam;

	if ( pStuffObj->GetType() == STUFFOBJTYPE_PROBECHIP ) {
		pScan->uChips += 1;
		pScan->bChipExportable = pStuffObj->IsJsonExportable();
	} else if ( pStuffObj->GetType() == STUFFOBJTYPE_TXTSEG ) {
		pScan->uTxtSegs += 1;
	}
	return TRUE;
}

// R31: a custom object can travel through the JSON exchange once both sides
// are in place - the object's Accept override writes its node, and the
// receiving editor has a factory registered for its type string through
// Gateway::RegStuffObjCreator. Copy / paste / drop / InsertJsonData then
// carry it natively and the drag-move guard (which asks IsJsonExportable)
// lets it through. An editor without the factory skips the node: the
// documented "an unregistered type is skipped" behaviour.
static BOOL TestCase_CustomRoundTrip() {
	HMEditor* pEditorA = NULL;
	HMEditor* pEditorB = NULL;
	HMEditor* pEditorC = NULL;
	HMEditorGateway* pGwA = NULL;
	HMEditorGateway* pGwB = NULL;
	HMEditorGateway* pGwC = NULL;
	PosObjBase* pPosObj = NULL;
	std::string strJson;
	unsigned int uWabc = 0;
	RoundTripScan scan;
	CPosObjBegin posBegin;

	uWabc = MeasureTxtWidth( _T("abc") );
	REG_CHECK( uWabc > 0, "CustomRoundTrip" );

	// A: text + an exportable chip; the factory is registered here as well, so
	//    a paste back into A would rebuild chips too
	pEditorA = NewAttachedEditor( 10, 10, 300, 150 );
	pGwA = pEditorA->GetGateway();
	pGwA->HoldKeyboardInputFocus();
	REG_CHECK( pGwA->RegStuffObjCreator( "probechip", CStuffObjProbeChip::CreateProbeChip ), "CustomRoundTrip" );
	REG_CHECK( InsertTextAtCaret( pGwA, _T("abc") ), "CustomRoundTrip" );
	REG_CHECK( pGwA->CreateCurCaretPosObj( &pPosObj ), "CustomRoundTrip" );
	REG_CHECK( pGwA->InsertStuffObj( pPosObj, new CStuffObjProbeChip( 40, 20, ZOOMSCALE_RAW, TRUE ) ), "CustomRoundTrip" );
	pGwA->DestroyPosObj( pPosObj );
	REG_CHECK( ExportWholeDocument( pGwA, strJson ), "CustomRoundTrip" );
	REG_CHECK( strstr( strJson.c_str(), "probechip" ) != NULL, "CustomRoundTrip" );   // the chip wrote its node
	REG_CHECK( strstr( strJson.c_str(), "\"abc\"" ) != NULL, "CustomRoundTrip" );

	// B: factory registered -> the text and the chip both come back
	pEditorB = NewAttachedEditor( 10, 10, 300, 150 );
	pGwB = pEditorB->GetGateway();
		pGwB->HoldKeyboardInputFocus();
	REG_CHECK( pGwB->RegStuffObjCreator( "probechip", CStuffObjProbeChip::CreateProbeChip ), "CustomRoundTrip" );
	REG_CHECK( pGwB->InsertJsonData( &posBegin, strJson ), "CustomRoundTrip" );
	REG_CHECK( pGwB->GetStuffObjCount() == 2, "CustomRoundTrip" );
	scan.uChips = 0;
	scan.uTxtSegs = 0;
	scan.bChipExportable = FALSE;
	pGwB->EnumStuffObjs( ScanRoundTrip, &scan );
	REG_CHECK( ( scan.uTxtSegs == 1 ) && ( scan.uChips == 1 ) && scan.bChipExportable, "CustomRoundTrip" );
	REG_CHECK( CollectText( pGwB ) == _T("abc"), "CustomRoundTrip" );
	// the rebuilt chip behaves like the original: one BACKSPACE at its right removes it whole
	ClickInView( pEditorB, 10 + (int)uWabc + 40 + 6, 10 + 10 );
	SendKeyDown( pEditorB, VK_BACK );
	PumpMessages();
	REG_CHECK( pGwB->GetStuffObjCount() == 1, "CustomRoundTrip" );
	REG_CHECK( CollectText( pGwB ) == _T("abc"), "CustomRoundTrip" );
	delete pEditorB;
	PumpMessages();

	// C: no factory -> the chip node is skipped, the text still arrives
	pEditorC = NewAttachedEditor( 10, 10, 300, 150 );
	pGwC = pEditorC->GetGateway();
	REG_CHECK( pGwC->InsertJsonData( &posBegin, strJson ), "CustomRoundTrip" );
	scan.uChips = 0;
	scan.uTxtSegs = 0;
	pGwC->EnumStuffObjs( ScanRoundTrip, &scan );
	REG_CHECK( ( scan.uTxtSegs == 1 ) && ( scan.uChips == 0 ), "CustomRoundTrip" );
	delete pEditorC;
	PumpMessages();

	delete pEditorA;
	PumpMessages();
	return TRUE;
}

// R32: the caret blinks for the keyboard focus holder only - an engine rule
// the host never has to maintain. A display-only editor never holds the
// keyboard focus, so its caret never blinks; a caret object rebuilt by a
// structural change follows the rule instead of coming back visible;
// SetPhyCaretVisible(FALSE) is an explicit override that survives rebuilds;
// the focus swap re-evaluates both carets, on the click path and on the
// Gateway path alike.
static BOOL TestCase_CaretVisibilityRule() {
	HMEditor* pEditorA = NULL;
	HMEditor* pEditorB = NULL;
	HMEditorGateway* pGwA = NULL;
	HMEditorGateway* pGwB = NULL;
	const StuffObjBase* pStuffObjHit = NULL;

	pEditorA = NewAttachedEditor( 10, 10, 300, 150 );   // attached with a click: the keyboard holder
	pGwA = pEditorA->GetGateway();
	REG_CHECK( pGwA->IsPhyCaretVisible(), "CaretVisibilityRule" );   // the holder blinks

	// the host override survives a caret rebuild (ClearAllContent destroys the
	// caret object; the click builds a new one)
	pGwA->SetPhyCaretVisible( FALSE );
	REG_CHECK( !pGwA->IsPhyCaretVisible(), "CaretVisibilityRule" );
	pGwA->ClearAllContent();
	PumpMessages();
	ClickInView( pEditorA, 12, 12 );
	REG_CHECK( InsertTextAtCaret( pGwA, _T("abc") ), "CaretVisibilityRule" );   // the click built a caret (a begin anchor on the empty document)
	REG_CHECK( pGwA->GetCurCaretHitTestStuffObj( &pStuffObjHit ), "CaretVisibilityRule" );   // now inside the text...
	REG_CHECK( !pGwA->IsPhyCaretVisible(), "CaretVisibilityRule" );                          // ... and still hidden
	pGwA->SetPhyCaretVisible( TRUE );
	REG_CHECK( pGwA->IsPhyCaretVisible(), "CaretVisibilityRule" );   // override cleared

	// a second editor takes the keyboard focus through the click path: A stops, B starts
	pEditorB = NewAttachedEditor( 10, 10, 300, 150 );
	pGwB = pEditorB->GetGateway();
	REG_CHECK( !pGwA->IsPhyCaretVisible(), "CaretVisibilityRule" );
	REG_CHECK( pGwB->IsPhyCaretVisible(), "CaretVisibilityRule" );

	// and back through the Gateway path
	pGwA->HoldKeyboardInputFocus();
	REG_CHECK( pGwA->IsPhyCaretVisible(), "CaretVisibilityRule" );
	REG_CHECK( !pGwB->IsPhyCaretVisible(), "CaretVisibilityRule" );

	delete pEditorB;
	PumpMessages();
	delete pEditorA;
	PumpMessages();
	return TRUE;
}

// R33: copy / paste through the clipboard with mention chips in the range -
// the chat output box is an editor like the input box, so a selection of
// "text chip text chip text" copies as JSON (chips included, the factory is
// registered on the receiving editor) and pastes back whole, both as a
// plain paste at the end and as a replacement of the active selection.
static BOOL TestCase_CopyPasteChips() {
	HMEditor* pEditor = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	const PosObjBase* pPosObjFwdDummy = NULL;
	const PosObjBase* pPosObjBwdDummy = NULL;
	std::basic_string< TCHAR > tstrText;
	unsigned int uCountBefore = 0;

	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	pGateway->HoldKeyboardInputFocus();
	REG_CHECK( pGateway->RegStuffObjCreator( "probechip", CStuffObjProbeChip::CreateProbeChip ), "CopyPasteChips" );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("abc") ), "CopyPasteChips" );
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "CopyPasteChips" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjProbeChip( 40, 20, ZOOMSCALE_RAW, TRUE ) ), "CopyPasteChips" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("def") ), "CopyPasteChips" );
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "CopyPasteChips" );
	REG_CHECK( pGateway->InsertStuffObj( pPosObj, new CStuffObjProbeChip( 40, 20, ZOOMSCALE_RAW, TRUE ) ), "CopyPasteChips" );
	pGateway->DestroyPosObj( pPosObj );
	REG_CHECK( InsertTextAtCaret( pGateway, _T("ghi") ), "CopyPasteChips" );
	REG_CHECK( pGateway->GetStuffObjCount() == 5, "CopyPasteChips" );   // txt chip txt chip txt
	pGateway->FlushPendingLayout();

	// copy the whole document, paste at the end: everything comes back
	pGateway->PickAll();
	pGateway->DoCopy();
	REG_CHECK( ReadClipboardText( tstrText ), "CopyPasteChips" );
	REG_CHECK( tstrText == _T("abcdefghi"), "CopyPasteChips" );          // the plain-text fallback carries the text
	ClickInView( pEditor, 10 + 290, 10 + 10 );                           // far right: the caret at the document end
	REG_CHECK( pGateway->GetPickRange( &pPosObjFwdDummy, &pPosObjBwdDummy ) == FALSE, "CopyPasteChips" );   // the selection is gone
	uCountBefore = pGateway->GetStuffObjCount();
	pGateway->DoPaste();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == uCountBefore + 5, "CopyPasteChips" );   // txt chip txt chip txt again
	REG_CHECK( CollectText( pGateway ) == _T("abcdefghiabcdefghi"), "CopyPasteChips" );
	printf( "HMEditor: REGRESS detail CopyPasteChips: count %u -> %u\n", uCountBefore, pGateway->GetStuffObjCount() );

	// paste over the active selection replaces it: PickAll covered all 10 objects, the
	// clipboard holds the original 5 (text chip text chip text) - those come back
	pGateway->PickAll();
	pGateway->DoPaste();
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == uCountBefore, "CopyPasteChips" );   // the selection (all 10) replaced by the 5 copied objects
	REG_CHECK( CollectText( pGateway ) == _T("abcdefghi"), "CopyPasteChips" );

	// the display-area recipe: a read-only editor still selects and copies (its Ctrl+C is
	// the host's job, DoCopy is the same call) - chips included
	pGateway->SetReadOnly( TRUE );
	pGateway->PickAll();
	pGateway->DoCopy();
	pGateway->ClearAllContent();
	pGateway->SetReadOnly( FALSE );
	ClickInView( pEditor, 12, 12 );   // the user clicks into the box before pasting (a caret is needed)
	pGateway->DoPaste();
	PumpMessages();
	REG_CHECK( ( pGateway->GetStuffObjCount() == 5 ) && ( CollectText( pGateway ) == _T("abcdefghi") ), "CopyPasteChips" );

	delete pEditor;
	PumpMessages();
	return TRUE;
}

// R34: typed text renders antialiased (the "jagged while typing" report).
// WM_CHAR gives every character the canvas default font - the LOGFONT the
// HMEditorCanvas constructor builds. That LOGFONT asked for ANSI_CHARSET
// with a face name that had decayed into U+FFFD garbage, so GDI realized
// the raster "MS Sans Serif": a bitmap font GDI cannot antialias at any
// lfQuality, and taller than requested (a 24 px cell for -18). Typed text
// came out 1-bit jagged while text carrying the host's own ClearType fonts
// (the Demo's output box) was smooth. Three pins: the default font asks for
// CLEARTYPE_QUALITY; GDI realizes it as the same TrueType face as an
// explicit "Microsoft YaHei" (a raster fallback has no TMPF_TRUETYPE and a
// different face); and the pixels - text typed character by character
// carries as many antialiased pixels as the same text inserted with the
// Demo's explicit ClearType font (relative to that reference, so the pin
// holds on grayscale-antialiased machines too). Latin and CJK samples.
static BOOL TestCase_TypedTextQuality() {
	HMEditor* pEditorTyped = NULL;
	HMEditor* pEditorRef = NULL;
	HMEditorGateway* pGateway = NULL;
	PosObjBase* pPosObj = NULL;
	const FontObject* pFontObjDefault = NULL;
	const FontObject* pFontObjRef = NULL;
	LOGFONT lFont;
	TEXTMETRIC tm;
	HDC hDC = NULL;
	HFONT hFontOld = NULL;
	TCHAR szFaceDefault[ LF_FACESIZE ];
	TCHAR szFaceRef[ LF_FACESIZE ];
	std::basic_string< TCHAR > tstrSample;
	const TCHAR* szLatin = _T("Hamburgefonstivy 0123 WAVaway");
	static const unsigned short s_aryCjk[] = { 0x5FAE, 0x8F6F, 0x96C5, 0x9ED1, 0x6D4B, 0x8BD5, 0x8F93, 0x5165 };   // by code point: the source stays ASCII
	unsigned int uFontIdRef = 0;
	unsigned int uInkTyped = 0;
	unsigned int uSoftTyped = 0;
	unsigned int uInkRef = 0;
	unsigned int uSoftRef = 0;
	size_t i = 0;
	int nSample = 0;
	BOOL bPass = TRUE;
	RECT rcViewTyped = { 10, 10, 310, 160 };
	RECT rcViewRef = { 10, 200, 310, 350 };

	// the reference font: the Demo's own recipe for its output box
	memset( &lFont, 0, sizeof( lFont ) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -18;
	lFont.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	uFontIdRef = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	pFontObjRef = FONTDEPOSITORY_INSTANCE->GetFontObj( uFontIdRef );   // one more reference for the DC work below

	for ( nSample = 0; nSample < 2; ++nSample ) {
		tstrSample = szLatin;
		if ( nSample == 1 ) {
			tstrSample.clear();
			for ( i = 0; i < sizeof( s_aryCjk ) / sizeof( s_aryCjk[0] ); ++i )
				tstrSample += (TCHAR)s_aryCjk[ i ];
		}
		// typed: one WM_CHAR per character, the input box path
		pEditorTyped = NewAttachedEditor( 10, 10, 300, 150 );
		pGateway = pEditorTyped->GetGateway();
		pGateway->HoldKeyboardInputFocus();
		for ( i = 0; i < tstrSample.length(); ++i )
			SendChar( pEditorTyped, tstrSample[ i ] );
		REG_CHECK( CountTextChars( pGateway ) == tstrSample.length(), "TypedTextQuality" );
		// the reference: the same text in one go, carrying the explicit font
		pEditorRef = NewAttachedEditor( 10, 200, 300, 150 );
		pGateway = pEditorRef->GetGateway();
		REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "TypedTextQuality" );
		REG_CHECK( pGateway->InsertRawTxtData( pPosObj, uFontIdRef, RGB(0,0,0), tstrSample.c_str() ), "TypedTextQuality" );
		pGateway->DestroyPosObj( pPosObj );
		pPosObj = NULL;

		uInkTyped = CountInkPixels( pEditorTyped, rcViewTyped, rcViewTyped, NULL, &uSoftTyped );
		uInkRef = CountInkPixels( pEditorRef, rcViewRef, rcViewRef, NULL, &uSoftRef );
		printf( "HMEditor: REGRESS detail TypedTextQuality %s: typed ink %u antialiased %u | explicit ClearType font ink %u antialiased %u\n",
			( nSample == 0 ) ? "latin" : "cjk", uInkTyped, uSoftTyped, uInkRef, uSoftRef );
		// the evidence before the pins: a failing run still leaves its picture
		SaveProbeBmp( ( nSample == 0 ) ? "r34_typed_latin" : "r34_typed_cjk", pEditorTyped, rcViewTyped );
		SaveProbeBmp( ( nSample == 0 ) ? "r34_ref_latin" : "r34_ref_cjk", pEditorRef, rcViewRef );
		bPass = ( bPass && ( uInkTyped > 0 ) && ( ( uSoftRef == 0 ) || ( uSoftTyped * 2 >= uSoftRef ) ) );

		if ( nSample == 0 ) {
			// the default font itself, as the typed characters carry it
			pFontObjDefault = FONTDEPOSITORY_INSTANCE->GetFontObj( pEditorTyped->GetGateway()->GetCanvas()->GetCurFontId() );
			if ( pFontObjDefault ) {
				pFontObjDefault->GetLOGFONT( lFont );
				hDC = ::CreateCompatibleDC( NULL );
				hFontOld = (HFONT)::SelectObject( hDC, pFontObjDefault->GetHFONT() );
				::GetTextFace( hDC, LF_FACESIZE, szFaceDefault );
				memset( &tm, 0, sizeof( tm ) );
				::GetTextMetrics( hDC, &tm );
				::SelectObject( hDC, pFontObjRef->GetHFONT() );
				::GetTextFace( hDC, LF_FACESIZE, szFaceRef );
				::SelectObject( hDC, hFontOld );
				::DeleteDC( hDC );
				hDC = NULL;
				printf( "HMEditor: REGRESS detail TypedTextQuality default font: lfQuality %d, TrueType %d, realized face %s the reference font\n",
					(int)lFont.lfQuality, (int)( ( tm.tmPitchAndFamily & TMPF_TRUETYPE ) != 0 ),
					( _tcscmp( szFaceDefault, szFaceRef ) == 0 ) ? "==" : "!=" );
				bPass = ( bPass && ( lFont.lfQuality == CLEARTYPE_QUALITY )
					&& ( ( tm.tmPitchAndFamily & TMPF_TRUETYPE ) != 0 )
					&& ( _tcscmp( szFaceDefault, szFaceRef ) == 0 ) );
				FONTDEPOSITORY_INSTANCE->ReleaseFontRef( pEditorTyped->GetGateway()->GetCanvas()->GetCurFontId() );
			} else {
				bPass = FALSE;
			}
		}

		delete pEditorTyped;
		delete pEditorRef;
		pEditorTyped = NULL;
		pEditorRef = NULL;
		PumpMessages();
	}
	// both samples measured (and dumped) above; the pixel pin comes last so a
	// failing latin sample does not hide the cjk numbers
	REG_CHECK( bPass, "TypedTextQuality" );
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( uFontIdRef );
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( uFontIdRef );
	return TRUE;
}

// R35: a picture whose file did not load is refused on the way into the
// document - it must not reach the layout. PicGdipObject already guarded the
// load (log + NULL image, IsValid()), but nothing asked on the insert paths:
// the layout sized the object from an unloaded image, 0xC0000005 in Release
// and an assert in Debug. Found 2026-12-27 when the fixture prune removed
// 7cpt.bmp and seven cases crashed instead of failing cleanly.
// Contract pinned here: refusal is a logged FALSE without an assert, the
// document is untouched (also when the caret sits inside a text run: the
// command refuses before splitting the run), a batch with one dead picture is
// refused as a whole, and a JSON paste drops the dead picture node but keeps
// its text. Ownership: the refused object is freed by the command, as on
// every other refused insert.
static BOOL TestCase_InsertMissingPicture() {
	TCHAR szPathMissingBmp[ MAX_PATH ];
	TCHAR szPathMissingGif[ MAX_PATH ];
	TCHAR szPathRealGif[ MAX_PATH ];
	REG_CHECK( MakeImagePath( _T("Image\\no_such_file.bmp"), szPathMissingBmp, MAX_PATH ), "InsertMissingPicture" );
	REG_CHECK( MakeImagePath( _T("Image\\no_such_file.gif"), szPathMissingGif, MAX_PATH ), "InsertMissingPicture" );
	REG_CHECK( MakeImagePath( _T("Image\\dwa.GIF"), szPathRealGif, MAX_PATH ), "InsertMissingPicture" );
	// the premise: the two paths really do not exist
	REG_CHECK( ::GetFileAttributes( szPathMissingBmp ) == INVALID_FILE_ATTRIBUTES, "InsertMissingPicture" );
	REG_CHECK( ::GetFileAttributes( szPathMissingGif ) == INVALID_FILE_ATTRIBUTES, "InsertMissingPicture" );

	// the objects know it themselves - the public IsValid() a host can ask
	// before building an insert
	{
		CStuffObjPicGdiplus objMissingBmp( szPathMissingBmp );
		CStuffObjPicGif objMissingGif( szPathMissingGif );
		CStuffObjPicGif objRealGif( szPathRealGif );
		REG_CHECK( !objMissingBmp.IsValid(), "InsertMissingPicture" );
		REG_CHECK( !objMissingGif.IsValid(), "InsertMissingPicture" );
		REG_CHECK( objRealGif.IsValid(), "InsertMissingPicture" );
	}

	// 1. the caret inside a text run: refused, the run stays intact
	HMEditor* pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	HMEditorGateway* pGateway = pEditor->GetGateway();
	REG_CHECK( InsertTextAtCaret( pGateway, _T("ab") ), "InsertMissingPicture" );
	unsigned int uCountBefore = pGateway->GetStuffObjCount();
	unsigned int uHeightBefore = pGateway->GetCurAllStuffObjTotalHeight();
	REG_CHECK( uCountBefore == 1, "InsertMissingPicture" );

	PosObjBase* pPosObj = NULL;
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "InsertMissingPicture" );
	REG_CHECK( !pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGdiplus( szPathMissingBmp ) ), "InsertMissingPicture" );
	REG_CHECK( !pGateway->InsertStuffObj( pPosObj, new CStuffObjPicGif( szPathMissingGif ) ), "InsertMissingPicture" );
	pGateway->DestroyPosObj( pPosObj );
	pPosObj = NULL;
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == uCountBefore, "InsertMissingPicture" );          // nothing entered
	REG_CHECK( pGateway->GetCurAllStuffObjTotalHeight() == uHeightBefore, "InsertMissingPicture" );
	REG_CHECK( CountTextChars( pGateway ) == 2, "InsertMissingPicture" );                      // "ab" still there
	delete pEditor;
	pEditor = NULL;
	PumpMessages();

	// 2. a batch holding one dead picture is refused as a whole (empty
	//    document: the stone command path)
	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "InsertMissingPicture" );
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "InsertMissingPicture" );
	{
		StuffObjBase* aryObjs[ 2 ] = { new CStuffObjPicGif( szPathRealGif ), new CStuffObjPicGdiplus( szPathMissingBmp ) };
		REG_CHECK( !pGateway->InsertStuffObjs( pPosObj, aryObjs, 2 ), "InsertMissingPicture" );
	}
	pGateway->DestroyPosObj( pPosObj );
	pPosObj = NULL;
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 0, "InsertMissingPicture" );                    // the live gif did not slip in either
	delete pEditor;
	pEditor = NULL;
	PumpMessages();

	// 3. a JSON paste carrying a dead picture node: the text around it lands
	std::string strJson;
	{
		HMEditor* pEditorSrc = NewAttachedEditor( 10, 10, 300, 150 );
		HMEditorGateway* pGatewaySrc = pEditorSrc->GetGateway();
		REG_CHECK( InsertTextAtCaret( pGatewaySrc, _T("ab") ), "InsertMissingPicture" );
		REG_CHECK( pGatewaySrc->CreateCurCaretPosObj( &pPosObj ), "InsertMissingPicture" );
		REG_CHECK( pGatewaySrc->InsertStuffObj( pPosObj, new CStuffObjPicGif( szPathRealGif ) ), "InsertMissingPicture" );
		pGatewaySrc->DestroyPosObj( pPosObj );
		pPosObj = NULL;
		PumpMessages();
		REG_CHECK( InsertTextAtCaret( pGatewaySrc, _T("cd") ), "InsertMissingPicture" );
		REG_CHECK( ExportWholeDocument( pGatewaySrc, strJson ), "InsertMissingPicture" );
		delete pEditorSrc;
		PumpMessages();
	}
	// the exporter wrote the gif path verbatim (ASCII file name): aim it at a
	// file that does not exist, the way a paste from another machine would
	std::string::size_type nPosGif = strJson.find( "dwa.GIF" );
	REG_CHECK( nPosGif != std::string::npos, "InsertMissingPicture" );
	strJson.replace( nPosGif, 7, "gone.GIF" );

	pEditor = NewAttachedEditor( 10, 10, 300, 150 );
	pGateway = pEditor->GetGateway();
	REG_CHECK( pGateway->CreateCurCaretPosObj( &pPosObj ), "InsertMissingPicture" );
	REG_CHECK( pGateway->InsertJsonData( pPosObj, strJson ), "InsertMissingPicture" );          // the paste as a whole succeeds
	pGateway->DestroyPosObj( pPosObj );
	pPosObj = NULL;
	PumpMessages();
	REG_CHECK( pGateway->GetStuffObjCount() == 2, "InsertMissingPicture" );                    // "ab" and "cd", no dead picture
	REG_CHECK( CountTextChars( pGateway ) == 4, "InsertMissingPicture" );
	delete pEditor;
	PumpMessages();
	return TRUE;
}

struct RegTestCase {
	const char* m_szName;
	BOOL ( *m_pfnTestCase )();
};

static RegTestCase s_aryTestCases[] = {
	{ "CallbackRegistry", TestCase_CallbackRegistry },   // fix 2026-10-24 #1
	{ "InsertJsonData",   TestCase_InsertJsonData },     // fix 2026-10-24 #2
	{ "ExportDataJson",   TestCase_ExportDataJson },     // fix 2026-10-24 #3
	{ "RoundTrip",        TestCase_RoundTrip },
	{ "Smoke",            TestCase_Smoke },
	{ "ClearAllContent",  TestCase_ClearAllContent },  // fix 2026-10-26 #7
	{ "InsertPicture",    TestCase_InsertPicture },    // 2026-10-26 ARM64 image-path incident
	{ "VKBackAcrossSegs", TestCase_VKBackAcrossSegments }, // doc/Design.md known bug
	{ "DeleteAfterPic",   TestCase_DeleteAfterPicture },   // doc/Design.md known bug
	{ "UndoDeleteRestore", TestCase_UndoDeleteRestore },   // Rollback BACK/DELETE caret restore
	{ "GifEngineTeardown", TestCase_GifEngineTeardown },   // exit assert after last GIF removed
	{ "LineStartClick",    TestCase_LineStartClick },      // doc/Design.md known bug
	{ "ShiftUpAcrossPic",  TestCase_ShiftUpAcrossPicture }, // doc/Design.md known bug
	{ "FirstLineHeight",   TestCase_FirstLineHeightStability }, // doc/Design.md known bug
	{ "TxtSegWordBreak",   TestCase_TxtSegWordBreak },   // segment-based line breaking
	{ "TxtSegWrapMatrix",  TestCase_TxtSegWrapMatrix },  // layout matrix: lines/CJK/edges/spaces/pairs/edits/resize
	{ "UndoRedoLimit",     TestCase_UndoRedoLimit },     // MAX_CMD_CACHE_COUNT cap, eviction, redo clearing
	{ "CmdLifecycle",      TestCase_CmdLifecycle },      // object ownership across redo-clear/cache-clear/eviction
	{ "CmdBehavior",       TestCase_CmdBehavior },       // editing semantics: split/merge/replace/pick-delete/bulk/color
	{ "Clipboard",         TestCase_Clipboard },         // copy/paste/cut over CF_UNICODETEXT and the private JSON format
	{ "ZoomScale",         TestCase_ZoomScale },         // Ctrl+wheel zoom: step, clamp, exact RAW return
	{ "Scrollable",        TestCase_Scrollable },        // the scrollbar decorator: wheel notches scroll whole lines
	{ "PicClamp",          TestCase_PicClamp },          // picture display cap: proportional fit, raw size survives
	{ "InlinePic",         TestCase_InlinePic },         // pictures flow inline; no room means their own line
	{ "CaretFocusSwitch",  TestCase_CaretFocusSwitch },  // focus switch hides previous holder's caret
	{ "ReadOnlyGate",      TestCase_ReadOnlyGate },      // SetReadOnly: typing blocked at the sink, no caret, copy/append work
	{ "EraseResidue",      TestCase_EraseResidue },      // doc/Design.md open item: a vacated area is painted back to background
	{ "Kinsoku",           TestCase_Kinsoku },           // CJK kinsoku: a closing punct never opens a line, an opening one never ends it
	{ "AtomicObject",      TestCase_AtomicObject },      // a StuffObjBase-derived chip: click hook, whole pick, Stone caret, whole delete
	{ "DragGuard",         TestCase_DragGuard },         // a selection holding a non-exportable custom object is not movable
	{ "CustomRoundTrip",   TestCase_CustomRoundTrip },   // Accept override + registered factory: a custom object travels through JSON
	{ "CaretVisibilityRule", TestCase_CaretVisibilityRule }, // the caret blinks for the keyboard focus holder only; override survives rebuilds
	{ "CopyPasteChips",    TestCase_CopyPasteChips },    // clipboard round trip with chips in the range: paste at end, paste over selection
	{ "TypedTextQuality",  TestCase_TypedTextQuality },  // typed text antialiased: the canvas default font realizes as a TrueType face, not a raster fallback
	{ "InsertMissingPicture", TestCase_InsertMissingPicture }, // R35: an unloaded picture is refused on insert, never laid out; JSON paste keeps its text
};

int main() {
	Gdiplus::GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR uGdiplusToken = 0;
	volatile BOOL bCaseOK = FALSE;

	_set_error_mode( _OUT_TO_STDERR );
	signal( SIGABRT, OnSigAbort );
	Gdiplus::GdiplusStartup( &uGdiplusToken, &gdiplusStartupInput, NULL );

	HINSTANCE hInst = (HINSTANCE)::GetModuleHandle( NULL );
	if ( !CreateHiddenHostWindow( hInst ) ) {
		printf( "HMEditor: REGRESS harness FAIL (host window)\n" );
		return 100;
	}

	LOGFONT lFont;
	memset( &lFont, 0, sizeof(LOGFONT) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -18;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );
	g_uFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );

	int nCaseCount = sizeof( s_aryTestCases ) / sizeof( s_aryTestCases[0] );
	for ( volatile int i = 0; i < nCaseCount; ++i ) {
		// volatile: both are read after a longjmp out of an assert
		g_bInCase = TRUE;
		if ( setjmp( g_jmpAssert ) == 0 ) {
			bCaseOK = s_aryTestCases[i].m_pfnTestCase();
		} else {
			printf( "HMEditor: REGRESS %s FAIL (an assert() in the DLL aborted the case)\n", s_aryTestCases[i].m_szName );
			bCaseOK = FALSE;
		}
		g_bInCase = FALSE;
		if ( bCaseOK ) {
			printf( "HMEditor: REGRESS %s PASS\n", s_aryTestCases[i].m_szName );
			++s_nPass;
		} else {
			printf( "HMEditor: REGRESS %s FAIL\n", s_aryTestCases[i].m_szName );
			++s_nFail;
		}
	}

	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( g_uFontId );
	HMEditorShutdown();          // DLL contract: before GdiplusShutdown
	Gdiplus::GdiplusShutdown( uGdiplusToken );

	printf( "HMEditor: REGRESS summary %d pass, %d fail\n", s_nPass, s_nFail );
	return s_nFail;
}
