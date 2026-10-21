// TestHMScrollBar.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "TestHMScrollBar.h"
#include "HMScrollBar.h"
#include "HMScrollBarImageAdaptorBase.h"
#include "HMSBIADefault.h"
#include "HMSBDefs.h"
//
Gdiplus::GdiplusStartupInput m_gdiplusStartupInput;
ULONG_PTR m_gdiplusToken;
//
#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;								// current instance
TCHAR szTitle[MAX_LOADSTRING];					// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];			// the main window class name

HMScrollBar g_hmScrollBarV( HMScrollBar::ESB_VERT );
HMScrollBar g_hmScrollBarH( HMScrollBar::ESB_HORZ );
//
HMScrollBarImageAdaptorBase* g_pImageAdaptor = NULL;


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

 	// TODO: Place code here.
	MSG msg;
	HACCEL hAccelTable;

	//
	GdiplusStartup(&m_gdiplusToken, &m_gdiplusStartupInput, NULL);

	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_TESTHMSCROLLBAR, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow))
	{
		return FALSE;
	}

	hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_TESTHMSCROLLBAR));

	// Main message loop:
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	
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
	wcex.hIcon			= LoadIcon(hInstance, MAKEINTRESOURCE(IDI_TESTHMSCROLLBAR));
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= MAKEINTRESOURCE(IDC_TESTHMSCROLLBAR);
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

   hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

   if (!hWnd)
   {
      return FALSE;
   }
   // create HMEditor
   if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
	   return 0;
   }

   pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
   _tcsncpy_s( pPosBackSlash+1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("Image\\SCrollBarPic.png"), _TRUNCATE );
   g_pImageAdaptor = new HMSBIADefault( szFilePath );
	
   g_hmScrollBarV.SetImageAdaptor( g_pImageAdaptor );
   g_hmScrollBarV.SetBtnStartThick( 20 );
   g_hmScrollBarV.SetBtnEndThick( 20 );
   g_hmScrollBarV.AttachWindow( hWnd );




   g_hmScrollBarH.SetImageAdaptor( g_pImageAdaptor );
   g_hmScrollBarH.SetBtnStartThick( 20 );
   g_hmScrollBarH.SetBtnEndThick( 20 );
   g_hmScrollBarH.AttachWindow( hWnd );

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
	HMSBWndMsg wndMsg;
	
	wndMsg.m_hWnd = hWnd;
	wndMsg.m_message = message;
	wndMsg.m_wParam = wParam;
	wndMsg.m_lParam = lParam;
	wndMsg.m_bEatWndMsg = FALSE;
	wndMsg.m_lRes = 0;
	switch ( message )
	{
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_MOUSEMOVE:
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
		g_hmScrollBarV.OnWndMsg( &wndMsg );
		g_hmScrollBarH.OnWndMsg( &wndMsg );
		break;
	default:
		break;
	}

	//
	switch (message)
	{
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
		RECT rcClient;
		RECT rcScrollBar;
		HRGN hrgnClient;
		HRGN hrgnScrollBarV;
		HRGN hrgnScrollBarH;
		HBRUSH hBrushBK;

		hdc = BeginPaint(hWnd, &ps);
		// TODO: Add any drawing code here...
		
		g_hmScrollBarV.Draw( hdc, ps.rcPaint );
		g_hmScrollBarH.Draw( hdc, ps.rcPaint );
		//
		::GetClientRect( hWnd, &rcClient );
		hrgnClient = ::CreateRectRgn( rcClient.left, rcClient.top, rcClient.right, rcClient.bottom );
		g_hmScrollBarV.GetRect( rcScrollBar );
		hrgnScrollBarV = ::CreateRectRgn( rcScrollBar.left, rcScrollBar.top, rcScrollBar.right, rcScrollBar.bottom );
		g_hmScrollBarH.GetRect( rcScrollBar );
		hrgnScrollBarH = ::CreateRectRgn( rcScrollBar.left, rcScrollBar.top, rcScrollBar.right, rcScrollBar.bottom );
		//
		::SelectClipRgn( hdc, hrgnClient );
		::ExtSelectClipRgn( hdc, hrgnScrollBarV, RGN_DIFF );
		::ExtSelectClipRgn( hdc, hrgnScrollBarH, RGN_DIFF );
		hBrushBK = ::CreateSolidBrush( RGB( 200, 200, 200 ) );
		
		::FillRect( hdc, &rcClient, hBrushBK );
		
		::DeleteObject( hBrushBK );
		::DeleteObject( hrgnScrollBarH );
		::DeleteObject( hrgnScrollBarV );
		::DeleteObject( hrgnClient );

		EndPaint(hWnd, &ps);
		break;
	case WM_RBUTTONDOWN:
		{
			
		}
		break;
	case WM_SIZE:
		{
			RECT rcClient;

			::GetClientRect( hWnd, &rcClient );
			g_hmScrollBarV.Move( rcClient.right - 30, rcClient.top + 5, 25, ( rcClient.bottom - rcClient.top - 10 ) );
			g_hmScrollBarH.Move( rcClient.left + 5, rcClient.bottom - 30, ( rcClient.right - rcClient.left - 40 ), 25 );
		}
		break;
	case WM_ERASEBKGND:
		{
			return 1;
		}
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
