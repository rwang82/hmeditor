// Minimal single-editor Win32 host. See Demo for chat-specific UI.
#include "stdafx.h"
#include <gdiplus.h>
#include "ScrollDecorator/HMEditorScrollable.h"
#include "HMEditor.h"

// Use system colors and buttons so the sample needs no image files.
class SystemScrollBar : public HMScrollBarImageAdaptorBase {
public:
	BOOL CalcWidthRaw( unsigned int& width ) override { width = GetSystemMetrics( SM_CXVSCROLL ); return TRUE; }
	BOOL CalcBtnStartThick( unsigned int& height ) override { height = GetSystemMetrics( SM_CYVSCROLL ); return TRUE; }
	BOOL CalcBtnEndThick( unsigned int& height ) override { return CalcBtnStartThick( height ); }

	void DrawScrollBar( HDC dc, HMScrollBar* bar ) override {
		RECT rc;
		_GetBkRect( rc, bar );
		FillRect( dc, &rc, GetSysColorBrush( COLOR_SCROLLBAR ) );
		_GetBtnStartRect( rc, bar );
		DrawFrameControl( dc, &rc, DFC_SCROLL, DFCS_SCROLLUP | ( _GetBtnStartState( bar ) == EBTNSTATE_PRE ? DFCS_PUSHED : 0 ) );
		_GetBtnEndRect( rc, bar );
		DrawFrameControl( dc, &rc, DFC_SCROLL, DFCS_SCROLLDOWN | ( _GetBtnEndState( bar ) == EBTNSTATE_PRE ? DFCS_PUSHED : 0 ) );
		if ( _GetBtnThumbRect( rc, bar ) )
			DrawFrameControl( dc, &rc, DFC_BUTTON, DFCS_BUTTONPUSH );
	}
};

static LRESULT CALLBACK WndProc( HWND wnd, UINT msg, WPARAM wp, LPARAM lp ) {
	HMEditorScrollable* editor = reinterpret_cast<HMEditorScrollable*>( GetWindowLongPtr( wnd, GWLP_USERDATA ) );
	PAINTSTRUCT ps;
	RECT rc;
	BOOL handled = FALSE;
	LRESULT result;

	if ( msg == WM_CREATE ) {
		editor = static_cast<HMEditorScrollable*>( reinterpret_cast<CREATESTRUCT*>( lp )->lpCreateParams );
		SetWindowLongPtr( wnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>( editor ) );
		editor->AttachWindow( wnd );
		editor->GetGateway()->SetEnterNeedCtrl( FALSE );
		return 0;
	}
	if ( !editor )
		return DefWindowProc( wnd, msg, wp, lp );

	switch ( msg ) {
	case WM_SIZE:
		if ( wp != SIZE_MINIMIZED ) {
			GetClientRect( wnd, &rc );
			if ( rc.right > 0 && rc.bottom > 0 ) {
				editor->Move( 0, 0, rc.right, rc.bottom );
				InvalidateRect( wnd, NULL, FALSE );
			}
		}
		return 0;
	case WM_PAINT:
		BeginPaint( wnd, &ps );
		editor->UpdateView( ps.hdc, ps.rcPaint );
		EndPaint( wnd, &ps );
		return 0;
	case WM_DESTROY:
		SetWindowLongPtr( wnd, GWLP_USERDATA, 0 );
		PostQuitMessage( 0 );
		return 0;
	case WM_KEYDOWN: case WM_CHAR:
	case WM_IME_STARTCOMPOSITION: case WM_IME_COMPOSITION: case WM_IME_ENDCOMPOSITION:
	case WM_IME_NOTIFY: case WM_IME_REQUEST: case WM_IME_SETCONTEXT:
	case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN:
	case WM_MOUSEMOVE: case WM_MOUSEWHEEL: case WM_SETCURSOR:
	case WM_SETFOCUS: case WM_KILLFOCUS:
	case WM_HMEDITOR_DRAWGIFTRIGGER:
	case WM_HMEDITOR_PHYCARET_BLINK1FRAME:
	case WM_HMEDITOR_PHYCARET_DRAW2ORIGIN:
		result = editor->GetWndMsgSink()->OnWndMsg( wnd, msg, wp, lp, &handled );
		if ( handled )
			return result;
		break;
	}
	return DefWindowProc( wnd, msg, wp, lp );
}

static int RunSample( HINSTANCE instance, int show ) {
	SystemScrollBar scrollBar;
	HMEditorScrollable editor;
	WNDCLASS wc = {};
	HWND wnd;
	MSG msg;
	BOOL status;
	POINT start = { 2, 2 };

	wc.hInstance = instance;
	wc.lpszClassName = _T("HMEditorSample");
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor( NULL, IDC_IBEAM );
	if ( !RegisterClass( &wc ) )
		return 1;

	editor.SetScrollBarImageAdaptor( &scrollBar );
	wnd = CreateWindow( wc.lpszClassName, _T("HMEditor Sample"), WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 640, 360, NULL, NULL, instance, &editor );
	if ( !wnd )
		return 1;

	ShowWindow( wnd, show );
	UpdateWindow( wnd );
	editor.GetGateway()->HoldKeyboardInputFocus();
	editor.GetGateway()->SetNewCaretPos( start );
	while ( ( status = GetMessage( &msg, NULL, 0, 0 ) ) > 0 ) {
		TranslateMessage( &msg );
		DispatchMessage( &msg );
	}
	return status == -1 ? 1 : static_cast<int>( msg.wParam );
}

int APIENTRY _tWinMain( HINSTANCE instance, HINSTANCE, LPTSTR, int show ) {
	Gdiplus::GdiplusStartupInput input;
	ULONG_PTR token;
	int result;

	if ( Gdiplus::GdiplusStartup( &token, &input, NULL ) != Gdiplus::Ok )
		return 1;
	// Destroy the editor and its adapter before releasing DLL and GDI+ resources.
	result = RunSample( instance, show );
	HMEditorShutdown();
	Gdiplus::GdiplusShutdown( token );
	return result;
}
