// Demo.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "Demo.h"
#include "HMEditor.h"
#include "../ScrollDecorator/HMEditorScrollable.h"
#include "../StuffObjs/StuffObjPicGif.h"
#include "../StuffObjs/StuffObjPicGdiplus.h"
#include "../StuffObjAttris/StuffObjAttriFont.h"
#include "../StuffObjAttris/StuffObjAttriTxtClr.h"
#include "../Common/MemFuncPack.h"
#include "../Common/FuncPack.h"
#include "../ScrollDecorator/HMSBIADefault.h"
#include "../inc/FontDepository.h"
#include "OutSideStuffObjs/StuffObjLinkAddr.h"
#include "DropTarget.h"
#include <assert.h>
#include <gdiplus.h>
#include <io.h>
#include "tchar.h"
#include "Commdlg.h"
#include "AtlConv.h"

#define MAX_LOADSTRING 100
#define CTRLID_BTN_INSERTBMP (25800)
#define CTRLID_BTN_INSERTGIF (25801)
#define CTRLID_BTN_INSERTBMP_R (25802)
#define CTRLID_BTN_INSERTGIF_R (25803)
#define CTRLID_BTN_SELFONT_L (25804)
#define CTRLID_BTN_INSERT_LINKADDR_L (25805)
#define CTRLID_BTN_DELSTUFFOBJARRAY_L (25806)
#define MENUITEMID_SHOW_JSONDATA_L (25807)
#define MENUITEMID_SHOW_JSONDATA_R (25808)
#define CTRLID_BTN_CLEARSCREEN_L (25809)
#define CTRLID_RAWEDITOR_L (25810)

//
#ifndef GET_X_LPARAM
#	define GET_X_LPARAM( lParam ) (INT16)LOWORD( lParam )
#endif //GET_X_LPARAM
//
#ifndef GET_Y_LPARAM
#	define GET_Y_LPARAM( lParam ) (INT16)HIWORD( lParam )
#endif //GET_Y_LPARAM
//
CDropTarget g_dropTarget;
// GDI+
Gdiplus::GdiplusStartupInput m_gdiplusStartupInput;
ULONG_PTR m_gdiplusToken;
// Global Variables:
HINSTANCE hInst;								// current instance
TCHAR szTitle[MAX_LOADSTRING];					// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];			// the main window class name
HWND hMainWnd = NULL;
//
//HMEditor g_instanceEditorL;
HMEditorScrollable g_instanceEditorL;
//HMEditor g_instanceEditorR;
HMEditorScrollable g_instanceEditorR;
//
HMScrollBarImageAdaptorBase* g_pImageAdaptor = NULL;

HWND hWndBtnInsertBmpR = NULL;
HWND hWndBtnInsertGifR = NULL;
//
HWND hWndBtnSelFontL = NULL;
HWND hWndBtnInsertLinkAddrL = NULL;
HWND hWndBtnTestDeleteStuffObjArray = NULL;
HWND hWndBtnClearScreen = NULL;
//
HWND hWndRawEditorL = NULL;

// Forward declarations of functions included in this code module:
ATOM				MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK	About(HWND, UINT, WPARAM, LPARAM);
static BOOL InsertGifToEditor( HMEditorScrollable* pEditor, TCHAR* szGifPicPath );
static BOOL InsertBmpToEditor( HMEditorScrollable* pEditor, TCHAR* szBmpPicPath );
static BOOL InsertGifToEditor( HMEditorScrollable* pEditor, TCHAR* aryGifPicPath[], unsigned int uGifPicCount );
static unsigned int CreateLinkAddrFontId();

int APIENTRY _tWinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPTSTR    lpCmdLine,
                     int       nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

	//
	DWORD dwRes = OleInitialize( NULL );
	if ( dwRes != S_OK ) {
		assert( FALSE );
	}
 	// TODO: Place code here.
	MSG msg;
	HACCEL hAccelTable;

	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_DEMO, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);
	
	// START GDI+ SUB SYSTEM
	GdiplusStartup(&m_gdiplusToken, &m_gdiplusStartupInput, NULL);

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow))
	{
		return FALSE;
	}

	hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_DEMO));

	// Main message loop:
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	
	HMScrollBarImageAdaptorBase* pImageAdaptorOld = NULL;
	pImageAdaptorOld = g_instanceEditorL.SetScrollBarImageAdaptor( NULL );
	assert( pImageAdaptorOld == g_pImageAdaptor );
	pImageAdaptorOld = g_instanceEditorR.SetScrollBarImageAdaptor( NULL );
	assert( pImageAdaptorOld == g_pImageAdaptor );
	if ( g_pImageAdaptor ) {
		delete g_pImageAdaptor;
		g_pImageAdaptor = NULL;
	}

	// release all GDI+ images held by HMEditor.dll before GDI+ shutdown.
	HMEditorShutdown();

	Gdiplus::GdiplusShutdown( m_gdiplusToken );

	OleUninitialize();

	return (int) msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
//  COMMENTS:
//
//    This function and its usage are only necessary if you want this code
//    to be compatible with Win32 systems prior to the 'RegisterClassEx'
//    function that was added to Windows 95. It is important to call this function
//    so that the application will get 'well formed' small icons associated
//    with it.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX);

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= LoadIcon(hInstance, MAKEINTRESOURCE(IDI_DEMO));
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= MAKEINTRESOURCE(IDC_DEMO);
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

	return RegisterClassEx(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   HWND hWnd;
   TCHAR szFilePath[MAX_PATH];
   TCHAR* pPosBackSlash = NULL;

   hInst = hInstance; // Store instance handle in our global variable

   hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
      200, 200, 500, 400, NULL, NULL, hInstance, NULL);

   if (!hWnd)
   {
      return FALSE;
   }

   hMainWnd = hWnd;

   //
   if ( !g_dropTarget.RegDropWnd( hWnd ) ) {
	   assert( FALSE );
   }
	g_dropTarget.AddBinding( g_instanceEditorL.GetGateway() );
	g_dropTarget.AddBinding( g_instanceEditorR.GetGateway() );

   // create HMEditor
   if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
	   return 0;
   }
   pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
   _tcsncpy_s( pPosBackSlash+1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\SCrollBarPic.png"), _TRUNCATE );
	g_pImageAdaptor = new HMSBIADefault( szFilePath );
	//
   g_instanceEditorL.SetScrollBarImageAdaptor( g_pImageAdaptor );
	g_instanceEditorL.AttachWindow( hWnd );
	g_instanceEditorL.Move( 25, 10, 100, 100 );
	g_instanceEditorL.GetGateway()->SetEnterNeedCtrl( FALSE );

	g_instanceEditorR.SetScrollBarImageAdaptor( g_pImageAdaptor );
	g_instanceEditorR.AttachWindow( hWnd );
	g_instanceEditorR.Move( 25, 10, 100, 100 );

	// create button.
	{
		HWND hWndBtnInsertBmp;
		HWND hWndBtnInsertGif;

		hWndBtnInsertBmp = ::CreateWindow( _T("Button"), _T("Insert BMP"), WS_CHILD|WS_VISIBLE, 0, 0, 100, 30, hWnd, (HMENU)CTRLID_BTN_INSERTBMP, hInstance, NULL );
		hWndBtnInsertGif = ::CreateWindow( _T("Button"), _T("Insert Gif"), WS_CHILD|WS_VISIBLE, 100, 0, 100, 30, hWnd, (HMENU)CTRLID_BTN_INSERTGIF, hInstance, NULL );
		hWndBtnSelFontL = ::CreateWindow( _T("Button"), _T("A"), WS_CHILD|WS_VISIBLE, 0, 35, 25, 25, hWnd, (HMENU)CTRLID_BTN_SELFONT_L, hInstance, NULL );
		hWndBtnInsertLinkAddrL = ::CreateWindow( _T("Button"), _T("L"), WS_CHILD|WS_VISIBLE, 0, 65, 25, 25, hWnd, (HMENU)CTRLID_BTN_INSERT_LINKADDR_L, hInstance, NULL );
		hWndBtnTestDeleteStuffObjArray = ::CreateWindow( _T("Button"), _T("D"), WS_CHILD|WS_VISIBLE, 0, 95, 25, 25, hWnd, (HMENU)CTRLID_BTN_DELSTUFFOBJARRAY_L, hInstance, NULL );
		hWndBtnClearScreen = ::CreateWindow( _T("Button"), _T("C"), WS_CHILD|WS_VISIBLE, 0, 125, 25, 25, hWnd, (HMENU)CTRLID_BTN_CLEARSCREEN_L, hInstance, NULL );

		hWndBtnInsertBmpR = ::CreateWindow( _T("Button"), _T("Insert BMP"), WS_CHILD|WS_VISIBLE, 200, 0, 100, 30, hWnd, (HMENU)CTRLID_BTN_INSERTBMP_R, hInstance, NULL );
		hWndBtnInsertGifR = ::CreateWindow( _T("Button"), _T("Insert Gif"), WS_CHILD|WS_VISIBLE, 300, 0, 100, 30, hWnd, (HMENU)CTRLID_BTN_INSERTGIF_R, hInstance, NULL );
		//
		hWndRawEditorL = ::CreateWindow( _T("Edit"), _T("say something."), WS_CHILD|WS_VISIBLE, 0, 0, 200, 30, hWnd, (HMENU)CTRLID_RAWEDITOR_L, hInstance, NULL );

	}
	
   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE:  Processes messages for the main window.
//
//  WM_COMMAND	- process the application menu
//  WM_PAINT	- Paint the main window
//  WM_DESTROY	- post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId, wmEvent;
	PAINTSTRUCT ps;
	HDC hdc;
	WndMsgSinkBase* pWndMsgSink = NULL;
	BOOL bEatWndMsg = FALSE;
	LRESULT lRes;

	pWndMsgSink = g_instanceEditorL.GetWndMsgSink();
	if ( pWndMsgSink ) {
		switch ( message )
		{
		case WM_IME_CHAR:
		case WM_IME_COMPOSITION:
		case WM_IME_COMPOSITIONFULL:
		case WM_IME_CONTROL:
		case WM_IME_ENDCOMPOSITION:
		case WM_IME_KEYDOWN:
		case WM_IME_KEYUP:
		case WM_IME_NOTIFY:
		case WM_IME_REQUEST:
		case WM_IME_SELECT:
		case WM_IME_SETCONTEXT:
		case WM_IME_STARTCOMPOSITION:
		case WM_LBUTTONDOWN:
		case WM_LBUTTONUP:
		case WM_RBUTTONDOWN:
		case WM_MOUSEMOVE:
		case WM_MOUSEWHEEL:
		case WM_SETFOCUS:
		case WM_KILLFOCUS:
		case WM_KEYDOWN:
		case WM_CHAR:
		case WM_SETCURSOR:
		case WM_HMEDITOR_DRAWGIFTRIGGER:
		case WM_HMEDITOR_PHYCARET_BLINK1FRAME:
		case WM_HMEDITOR_PHYCARET_DRAW2ORIGIN:
			{
				bEatWndMsg = FALSE;
				lRes = pWndMsgSink->OnWndMsg( hWnd, message, wParam, lParam, &bEatWndMsg );
				if ( bEatWndMsg )
					return lRes;
			}
			break;
		default:
			break;
		}
	}
	//
	pWndMsgSink = g_instanceEditorR.GetWndMsgSink();
	if ( pWndMsgSink ) {
		switch ( message )
		{
		case WM_IME_STARTCOMPOSITION:
		case WM_LBUTTONDOWN:
		case WM_LBUTTONUP:
		case WM_RBUTTONDOWN:
		case WM_MOUSEMOVE:
		case WM_MOUSEWHEEL:
		case WM_SETFOCUS:
		case WM_KILLFOCUS:
		case WM_KEYDOWN:
		case WM_CHAR:
		case WM_SETCURSOR:
		case WM_HMEDITOR_DRAWGIFTRIGGER:
		case WM_HMEDITOR_PHYCARET_BLINK1FRAME:
		case WM_HMEDITOR_PHYCARET_DRAW2ORIGIN:
			{
				bEatWndMsg = FALSE;
				lRes = pWndMsgSink->OnWndMsg( hWnd, message, wParam, lParam, &bEatWndMsg );
				if ( bEatWndMsg )
					return lRes;
			}
			break;
		default:
			break;
		}
	}
	
	switch (message)
	{
	case WM_RBUTTONDOWN:
		{
			RECT rcEditorL;
			POINT ptMouse;

			ptMouse.x = GET_X_LPARAM( lParam );
			ptMouse.y = GET_Y_LPARAM( lParam );
			g_instanceEditorL.GetRect( rcEditorL );
			if ( ::PtInRect( &rcEditorL, ptMouse ) ) {
				HMENU hPopupMenu;
				MENUITEMINFO menuItemInfo;
				POINT ptCursor;

				::GetCursorPos( &ptCursor );
				menuItemInfo.cbSize = sizeof( MENUITEMINFO );
				menuItemInfo.wID = MENUITEMID_SHOW_JSONDATA_L;
				menuItemInfo.fMask = MIIM_ID | MIIM_STRING;
				menuItemInfo.dwTypeData = _T("chilema?");
				hPopupMenu = ::CreatePopupMenu();
				::InsertMenuItem( hPopupMenu, 0, TRUE, &menuItemInfo );
				::TrackPopupMenu( hPopupMenu, TPM_LEFTALIGN|TPM_TOPALIGN, ptCursor.x, ptCursor.y, 0, hWnd, NULL );
			}
		}
		break;
	case WM_COMMAND:
		wmId    = LOWORD(wParam);
		wmEvent = HIWORD(wParam);
		// Parse the menu selections:
		switch (wmId)
		{
		case MENUITEMID_SHOW_JSONDATA_L:
			{
				::OutputDebugString( _T("MENUITEMID_SHOW_JSONDATA_L.\n") );
				unsigned int uStuffObjTotal;
				//PosObjBase* pPosObjBegin = NULL;
				//PosObjBase* pPosObjEnd = NULL;
				const PosObjBase* pPosObjBegin = NULL;
				const PosObjBase* pPosObjEnd = NULL;
				std::string strDataExportJson;
				char* pDataExportBuf = NULL;
				unsigned int uBufSize = 0;

				uStuffObjTotal = g_instanceEditorL.GetGateway()->GetStuffObjCount();
				if ( uStuffObjTotal == 0 )
					return 0;
				if ( !g_instanceEditorL.GetGateway()->GetPickRange( &pPosObjBegin, &pPosObjEnd ) )
					return 0;
				//pPosObjBegin = new CPosObjBegin();
				//CFuncPack fpkDelPosObjBegin( gfnDelAnyObj< PosObjBase >, pPosObjBegin );
				//pPosObjEnd = new CPosObjStone( uStuffObjTotal - 1, CPosObjStone::ESIDETYPE_RIGHT );
				//CFuncPack fpkDelPosObjEnd( gfnDelAnyObj< PosObjBase >, pPosObjEnd );
				// 
				if ( !g_instanceEditorL.GetGateway()->ExportDataJson( pPosObjBegin, pPosObjEnd, NULL, uBufSize ) )
					return 0;
				pDataExportBuf = new char[ uBufSize ];
				CFuncPack fpkDelDataExportBuf( gfnDelAnyObj< char >, pDataExportBuf );
				if ( !g_instanceEditorL.GetGateway()->ExportDataJson( pPosObjBegin, pPosObjEnd, pDataExportBuf, uBufSize ) )
					return 0;
				
				USES_CONVERSION;
				::MessageBox( hWnd, CA2CT( pDataExportBuf ), _T("Json Data Export:"), MB_OK );
			}
			break;
		case CTRLID_BTN_DELSTUFFOBJARRAY_L:
			{
				unsigned int uStuffObjTotal;
				
				uStuffObjTotal = g_instanceEditorL.GetGateway()->GetStuffObjCount();
				if ( uStuffObjTotal < 3 )
					return 0;
				g_instanceEditorL.GetGateway()->DelStuffObjs( 1, uStuffObjTotal - 2 );

				::SetFocus( hMainWnd );
				return 1;
			}
			break;
		case CTRLID_BTN_CLEARSCREEN_L:
			{
				unsigned int uStuffObjTotal;

				uStuffObjTotal = g_instanceEditorL.GetGateway()->GetStuffObjCount();
				if ( uStuffObjTotal == 0 )
					return 0;
				g_instanceEditorL.GetGateway()->DelStuffObjs( 0, uStuffObjTotal );
				g_instanceEditorL.GetGateway()->ClearCmdCache();
				::SetFocus( hMainWnd );
			}
			break;
		case CTRLID_BTN_INSERT_LINKADDR_L:
			{
				PosObjBase* pCurCaretPosObj = NULL;
				HMEditorGateway* pEditorGatewayL = NULL;
				CStuffObjLinkAddr* pStuffObjLinkAddr = NULL;
				unsigned int uFontIdLinkAddr;
				
				pEditorGatewayL = g_instanceEditorL.GetGateway();
				uFontIdLinkAddr = CreateLinkAddrFontId();
				pStuffObjLinkAddr = new CStuffObjLinkAddr( _T("www.example.com"), uFontIdLinkAddr, pEditorGatewayL->GetCanvas() );
				FONTDEPOSITORY_INSTANCE->ReleaseFontRef( uFontIdLinkAddr );

				if ( !pEditorGatewayL->CreateCurCaretPosObj( &pCurCaretPosObj ) )
					return 0;
				g_instanceEditorL.GetGateway()->InsertStuffObj( pCurCaretPosObj, pStuffObjLinkAddr );

				::SetFocus( hMainWnd );
			}
			break;
		case CTRLID_BTN_SELFONT_L:
			{
				HMEditorGateway* pEditorGateway = NULL;
				const PosObjBase* pPosObjForward = NULL;
				const PosObjBase* pPosObjBackward = NULL;
				HMEditorGateway::stuffobjattri_container_type containerAttri;
				StuffObjAttriFont* pAttriFont = NULL;
				StuffObjAttriTxtClr* pAttriTxtClr = NULL;
				unsigned int uFontId;
				LOGFONT lFont;
				
				CFuncPack fpkSetFocusBack2Editor( ::SetFocus, hMainWnd ); 
				// get uFontId.
				memset( &lFont, 0, sizeof(LOGFONT) );
				//lFont.lfCharSet = ANSI_CHARSET;
				lFont.lfCharSet = GB2312_CHARSET;
				_tcscpy_s( lFont.lfFaceName, _T("΢���ź�") );
				//_tcscpy_s( lFont.lfFaceName, _T("�����п�") );
				lFont.lfHeight = -32;
				lFont.lfWeight = FW_BOLD;
				uFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
				CMemFuncPack mfpkReleaseFontObj( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontId );
				//
				pAttriFont = new StuffObjAttriFont( uFontId );
				CFuncPack fpkDelAttriFont( gfnDelAnyObj< StuffObjAttriFont >, pAttriFont );
				containerAttri.push_back( pAttriFont );
				//
				pAttriTxtClr = new StuffObjAttriTxtClr( RGB(200, 100, 100) );
				CFuncPack fpkDelAttriTxtClr( gfnDelAnyObj< StuffObjAttriTxtClr >, pAttriTxtClr );
				containerAttri.push_back( pAttriTxtClr );
				//
 				pEditorGateway = g_instanceEditorL.GetGateway();
				if ( !pEditorGateway->GetPickRange( &pPosObjForward, &pPosObjBackward ) ) {
					return 0;
				}
				pEditorGateway->SetAttributes( pPosObjForward, pPosObjBackward, containerAttri, TRUE );
				
			}
			break;
		case CTRLID_BTN_INSERTBMP:
			{
				TCHAR szFilePath[ MAX_PATH ];
				TCHAR* pPosBackSlash = NULL;
				if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
					return 0;
				}
				pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
				_tcsncpy_s( pPosBackSlash+1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\7cpt.bMp"), _TRUNCATE );

				InsertBmpToEditor( &g_instanceEditorL, szFilePath );

				g_instanceEditorL.GetGateway()->HoldKeyboardInputFocus();

				::SetFocus( hMainWnd );
			}
			break;
		case CTRLID_BTN_INSERTGIF:
			{
				TCHAR szFilePath[ MAX_PATH ];
				TCHAR* pPosBackSlash = NULL;
				// get pNewStuffObj
				if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
					return 0;
				}
				pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
				_tcsncpy_s( pPosBackSlash+1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\dwa.GIF"), _TRUNCATE );

				InsertGifToEditor( &g_instanceEditorL, szFilePath );

				g_instanceEditorL.GetGateway()->HoldKeyboardInputFocus();

				::SetFocus( hMainWnd );
			}
			break;
		case CTRLID_BTN_INSERTBMP_R:
			{
				TCHAR szFilePath[ MAX_PATH ];
				TCHAR* pPosBackSlash = NULL;
				if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
					return 0;
				}
				pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
				_tcsncpy_s( pPosBackSlash+1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\7cpt.bMp"), _TRUNCATE );

				InsertBmpToEditor( &g_instanceEditorR, szFilePath );

				g_instanceEditorR.GetGateway()->HoldKeyboardInputFocus();
				::SetFocus( hMainWnd );
			}
			break;
		case CTRLID_BTN_INSERTGIF_R:
			{
				TCHAR szFilePath[ MAX_PATH ];
				TCHAR* pPosBackSlash = NULL;
				TCHAR* aryFilePath[ 2 ];

				if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
					return 0;
				}
				pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
				_tcsncpy_s( pPosBackSlash+1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\dwa.GIF"), _TRUNCATE );
				aryFilePath[ 0 ] = new TCHAR[ MAX_PATH ];
				_tcscpy( aryFilePath[ 0 ], szFilePath );
				//
				if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
					return 0;
				}
				pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
				_tcsncpy_s( pPosBackSlash+1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\baiqiu.GIF"), _TRUNCATE );
				aryFilePath[ 1 ] = new TCHAR[ MAX_PATH ];
				_tcscpy( aryFilePath[ 1 ], szFilePath );

				InsertGifToEditor( &g_instanceEditorR, aryFilePath, (unsigned int)2 );
				g_instanceEditorR.GetGateway()->HoldKeyboardInputFocus();
				::SetFocus( hMainWnd );

				//////////////////////////////////////////////////////////////////////////
				//TCHAR szFilePath[ MAX_PATH ];
				//TCHAR* pPosBackSlash = NULL;

				////
				//if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
				//	return 0;
				//}
				//pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
				//_tcscpy( pPosBackSlash+1, _T("Image\\dwa.GIF") );

				//InsertGifToEditor( &g_instanceEditorR, szFilePath );

				////
				//if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
				//	return 0;
				//}
				//pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
				//_tcscpy( pPosBackSlash+1, _T("Image\\baiqiu.gIf") );

				//InsertGifToEditor( &g_instanceEditorR, szFilePath );
				//
				//::SetFocus( hMainWnd );
			}
			break;
		case IDM_ABOUT:
			DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
			break;
		case IDM_EXIT:
			DestroyWindow(hWnd);
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
		}
		break;
	case WM_PAINT:
		hdc = BeginPaint(hWnd, &ps);
		// TODO: Add any drawing code here...
		DWORD dwBegin, dwEnd;
		TCHAR szMsg[100];
		HRGN hrgnClient;
		HRGN hrgnEditorL;
		HRGN hrgnEditorR;
		RECT rcEditorL;
		RECT rcEditorR;
		HBRUSH hBK;
		RECT rcClient;

		::GetClientRect( hWnd, &rcClient );
		g_instanceEditorL.GetRect( rcEditorL );
		g_instanceEditorR.GetRect( rcEditorR );

		hrgnClient = ::CreateRectRgn( rcClient.left, rcClient.top, rcClient.right, rcClient.bottom );
		hrgnEditorL = ::CreateRectRgn( rcEditorL.left, rcEditorL.top, rcEditorL.right, rcEditorL.bottom );
		hrgnEditorR = ::CreateRectRgn( rcEditorR.left, rcEditorR.top, rcEditorR.right, rcEditorR.bottom );
		dwBegin = ::GetTickCount();

		g_instanceEditorL.UpdateView( hdc, ps.rcPaint );
		g_instanceEditorR.UpdateView( hdc, ps.rcPaint );

		dwEnd = ::GetTickCount();
		_stprintf_s( szMsg, _T("WM_PAINT: 0.%03ds\n"), dwEnd - dwBegin );
		::OutputDebugString( szMsg );
		
		::SelectClipRgn( hdc, hrgnClient );
		::ExtSelectClipRgn( hdc, hrgnEditorL, RGN_DIFF );
		::ExtSelectClipRgn( hdc, hrgnEditorR, RGN_DIFF );

		hBK = ::CreateSolidBrush( RGB( 200, 200, 200 ) );

		::FillRect( hdc, &rcClient, hBK );

		::DeleteObject( hBK );
		DeleteObject( hrgnEditorL );
		DeleteObject( hrgnEditorR );
		DeleteObject( hrgnClient );

		EndPaint(hWnd, &ps);
		break;
	case WM_ERASEBKGND:
		{
			return 1;
		}
	case WM_SIZE:
		{
			RECT rcClient;

			::GetClientRect( hWnd, &rcClient );

			//g_instanceEditorL.Move( rcClient.left + 5, rcClient.top + 50, rcClient.right - 10, rcClient.bottom - 55 );
			g_instanceEditorL.Move( rcClient.left + 30, rcClient.top + 35, rcClient.right/2 - 35, rcClient.bottom - 80 );
			//
			::MoveWindow( hWndRawEditorL, rcClient.left+30, rcClient.bottom - 40, rcClient.right/2 - 35, rcClient.bottom - 5, FALSE );

			g_instanceEditorR.Move( rcClient.left + ( rcClient.right/2 + 5 ), rcClient.top + 35, rcClient.right/2 -35, rcClient.bottom - 80 );

			// move button.
			if ( hWndBtnInsertGifR ) {
				if ( rcClient.right <= 400 ) {
					::MoveWindow( hWndBtnInsertGifR, 300, 0, 100, 30, TRUE );
				} else {
					::MoveWindow( hWndBtnInsertGifR, rcClient.right - 100, 0, 100, 30, TRUE );
				}
			}

			if ( hWndBtnInsertBmpR ) {
				if ( rcClient.right <= 400 ) {
					::MoveWindow( hWndBtnInsertBmpR, 200, 0, 100, 30, TRUE );
				} else {
					::MoveWindow( hWndBtnInsertBmpR, rcClient.right - 200, 0, 100, 30, TRUE );
				}
			}
			
		}
		break;
	case WM_DESTROY:
		{
			if ( !g_dropTarget.RevokeDropWnd() ) {
				assert( FALSE );
			}
			PostQuitMessage(0);
		}
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	UNREFERENCED_PARAMETER(lParam);
	switch (message)
	{
	case WM_INITDIALOG:
		return (INT_PTR)TRUE;

	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
		{
			EndDialog(hDlg, LOWORD(wParam));
			return (INT_PTR)TRUE;
		}
		break;
	}
	return (INT_PTR)FALSE;
}

BOOL InsertGifToEditor( HMEditorScrollable* pEditor, TCHAR* aryGifPicPath[], unsigned int uGifPicCount ) {
	if ( !pEditor || !aryGifPicPath ) 
		return FALSE;
	HMEditorGateway* pEditorGateway = NULL;
	CStuffObjPicGif* pNewStuffObj = NULL;
	PosObjBase* pCurCaretPosObj = NULL;
	StuffObjBase** aryStuffObj = NULL;

	//
	// get pEditorGateway 
	pEditorGateway = pEditor->GetGateway();
	assert( pEditorGateway );
	if ( !pEditorGateway )
		return 0;
	//
	pEditorGateway->DelStuffObjsPicked();
	// get pCurCaretPosObj
	if ( !pEditorGateway->CreateCurCaretPosObj( &pCurCaretPosObj ) ) {
		goto err_insertgif;
	}
	//
	//pNewStuffObj = new CStuffObjPicGif( szGifPicPath );
	aryStuffObj = new StuffObjBase*[ uGifPicCount ];
	for ( unsigned int uIndex = 0; uIndex<uGifPicCount; ++uIndex ) {
		aryStuffObj[ uIndex ] = new CStuffObjPicGif( aryGifPicPath[uIndex] );
	}

	//if ( !pEditorGateway->InsertStuffObj( pCurCaretPosObj, pNewStuffObj ) ) {
	//	assert( FALSE );
	//	delete pCurCaretPosObj;
	//	goto err_insertgif;
	//}
	if ( !pEditorGateway->InsertStuffObjs( pCurCaretPosObj, aryStuffObj, uGifPicCount ) ) {
		assert( FALSE );
		delete pCurCaretPosObj;
		goto err_insertgif;
	}

	delete []aryStuffObj;
	delete pCurCaretPosObj;
	return TRUE;

err_insertgif:
	if ( pCurCaretPosObj ) {
		delete pCurCaretPosObj;
	}
	pCurCaretPosObj = NULL;
	//
	if ( pNewStuffObj ) {
		delete pNewStuffObj;
	}
	pNewStuffObj = NULL;

	return FALSE;
}

BOOL InsertGifToEditor( HMEditorScrollable* pEditor, TCHAR* szGifPicPath ) {
	if ( !pEditor || !szGifPicPath || ( 0 != _taccess_s( szGifPicPath, 0 ) ) ) 
		return FALSE;
	HMEditorGateway* pEditorGateway = NULL;
	StuffObjBase* pNewStuffObj = NULL;
	PosObjBase* pCurCaretPosObj = NULL;

	//
	// get pEditorGateway 
	pEditorGateway = pEditor->GetGateway();
	assert( pEditorGateway );
	if ( !pEditorGateway )
		return 0;
	//
	pEditorGateway->DelStuffObjsPicked();
	// get pCurCaretPosObj
	if ( !pEditorGateway->CreateCurCaretPosObj( &pCurCaretPosObj ) ) {
		unsigned int uStuffObjCount;

		uStuffObjCount = pEditorGateway->GetStuffObjCount();
		if ( uStuffObjCount == 0 )
			pCurCaretPosObj = new CPosObjBegin();
		else
			pCurCaretPosObj = new CPosObjStone( uStuffObjCount - 1, CPosObjStone::ESIDETYPE_RIGHT );
	}
	//
	pNewStuffObj = new CStuffObjPicGif( szGifPicPath );

	if ( !pEditorGateway->InsertStuffObj( pCurCaretPosObj, pNewStuffObj ) ) {
		assert( FALSE );
		delete pCurCaretPosObj;
		goto err_insertgif;
	}
	//if ( !pEditorGateway->InsertStuffObjs( pCurCaretPosObj, &pNewStuffObj, 1 ) ) {
	//	assert( FALSE );
	//	delete pCurCaretPosObj;
	//	goto err_insertgif;
	//}

	delete pCurCaretPosObj;
	return TRUE;

err_insertgif:
	if ( pCurCaretPosObj ) {
		delete pCurCaretPosObj;
	}
	pCurCaretPosObj = NULL;
	//
	if ( pNewStuffObj ) {
		delete pNewStuffObj;
	}
	pNewStuffObj = NULL;

	return FALSE;
}

BOOL InsertBmpToEditor( HMEditorScrollable* pEditor, TCHAR* szBmpPicPath ) {
	if ( !pEditor || !szBmpPicPath || ( 0 != _taccess_s( szBmpPicPath, 0 ) ) ) 
		return FALSE;
	HMEditorGateway* pEditorGateway = NULL;
	StuffObjBase* pNewStuffObj = NULL;
	PosObjBase* pCurCaretPosObj = NULL;

	// get pEditorGateway 
	pEditorGateway = pEditor->GetGateway();
	assert( pEditorGateway );
	if ( !pEditorGateway )
		return 0;
	//
	pEditorGateway->DelStuffObjsPicked();
	// get pCurCaretPosObj
	if ( !pEditorGateway->CreateCurCaretPosObj( &pCurCaretPosObj ) ) {
		unsigned int uStuffObjCount;

		uStuffObjCount = pEditorGateway->GetStuffObjCount();
		if ( uStuffObjCount == 0 )
			pCurCaretPosObj = new CPosObjBegin();
		else
			pCurCaretPosObj = new CPosObjStone( uStuffObjCount - 1, CPosObjStone::ESIDETYPE_RIGHT );
	}
	// get pNewStuffObj
	pNewStuffObj = new CStuffObjPicGdiplus( szBmpPicPath );

	if ( !pEditorGateway->InsertStuffObj( pCurCaretPosObj, pNewStuffObj ) ) {
		assert( FALSE );
		delete pCurCaretPosObj;
		goto err;
	}

	delete pCurCaretPosObj;
	return TRUE;

err:
	if ( pCurCaretPosObj ) {
		delete pCurCaretPosObj;
	}
	pCurCaretPosObj = NULL;
	//
	if ( pNewStuffObj ) {
		delete pNewStuffObj;
	}
	pNewStuffObj = NULL;

	return FALSE;
}

//
unsigned int CreateLinkAddrFontId() {
	LOGFONT lFont;
	unsigned int uFontId;

	memset( &lFont, 0, sizeof(LOGFONT) );
	lFont.lfCharSet = ANSI_CHARSET;
	lFont.lfUnderline = TRUE;
	_tcscpy_s( lFont.lfFaceName, _T("΢���ź�") );
	lFont.lfHeight = 20;
	//
	uFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );

	return uFontId;
}