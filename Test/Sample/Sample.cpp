// Sample.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "Sample.h"
#include "ScrollDecorator/HMEditorScrollable.h"
#include "ScrollDecorator/HMSBIADefault.h"
#include "HMEditor.h"

//
// GDI+
Gdiplus::GdiplusStartupInput m_gdiplusStartupInput;
ULONG_PTR m_gdiplusToken;
//
HMEditorScrollable g_instanceEditor;
BOOL InitHMEditor( HWND hWndAttach, HMEditorScrollable* pHMEditor );
void UninitHMEditor( HMEditorScrollable* pHMEditor );

//
#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;								// current instance
TCHAR szTitle[MAX_LOADSTRING];					// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];			// the main window class name

// Forward declarations of functions included in this code module:
ATOM				MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK	About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY _tWinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPTSTR    lpCmdLine,
                     int       nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);
	
	// START GDI+ SUB SYSTEM
	GdiplusStartup(&m_gdiplusToken, &m_gdiplusStartupInput, NULL);

 	// TODO: Place code here.
	MSG msg;
	HACCEL hAccelTable;

	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_SAMPLE, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow))
	{
		return FALSE;
	}

	hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_SAMPLE));

	// Main message loop:
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	UninitHMEditor( &g_instanceEditor );

	// release all GDI+ images held by HMEditor.dll before GDI+ shutdown.
	HMEditorShutdown();
	Gdiplus::GdiplusShutdown( m_gdiplusToken );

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
	wcex.hIcon			= LoadIcon(hInstance, MAKEINTRESOURCE(IDI_SAMPLE));
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= MAKEINTRESOURCE(IDC_SAMPLE);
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

   hInst = hInstance; // Store instance handle in our global variable

   hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

   if (!hWnd)
   {
      return FALSE;
   }

   InitHMEditor( hWnd, &g_instanceEditor );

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
	BOOL bEatWndMsg = FALSE;

	switch (message)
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
			WndMsgSinkBase* pWndMsgSink = g_instanceEditor.GetWndMsgSink();
			LRESULT lRes;
			
			bEatWndMsg = FALSE;
			lRes = pWndMsgSink->OnWndMsg( hWnd, message, wParam, lParam, &bEatWndMsg );
			if ( bEatWndMsg )
				return lRes;
		}
		break;
	default:
		break;
	}
	
	switch (message)
	{
	case WM_SIZE:
		{
			RECT rcClient;

			::GetClientRect( hWnd, &rcClient );
			g_instanceEditor.Move( rcClient.left + 30, rcClient.top + 35, 300, 300 );
		}
	case WM_COMMAND:
		wmId    = LOWORD(wParam);
		wmEvent = HIWORD(wParam);
		// Parse the menu selections:
		switch (wmId)
		{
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
		EndPaint(hWnd, &ps);
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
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

BOOL InitHMEditor( HWND hWndAttach, HMEditorScrollable* pHMEditor ) {
	if ( !pHMEditor ) 
		return FALSE;
	TCHAR szFilePath[MAX_PATH];
	TCHAR* pPosBackSlash = NULL;
	HMScrollBarImageAdaptorBase* pImageAdaptor = NULL;

	// create HMEditor
	if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
		return FALSE;
	}
	pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
	_tcsncpy_s( pPosBackSlash+1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\SCrollBarPic.png"), _TRUNCATE );
	pImageAdaptor = new HMSBIADefault( szFilePath );
	//
	pHMEditor->SetScrollBarImageAdaptor( pImageAdaptor );
	pHMEditor->AttachWindow( hWndAttach );
	pHMEditor->Move( 25, 10, 100, 100 );
	pHMEditor->GetGateway()->SetEnterNeedCtrl( FALSE );

	return TRUE;
}

void UninitHMEditor( HMEditorScrollable* pHMEditor ) {
	HMScrollBarImageAdaptorBase* pImageAdaptor = NULL;
	if ( !pHMEditor )
		return;
	
	pImageAdaptor = pHMEditor->SetScrollBarImageAdaptor( NULL );
	if ( pImageAdaptor ) {
		delete pImageAdaptor;
		pImageAdaptor = NULL;
	}
}