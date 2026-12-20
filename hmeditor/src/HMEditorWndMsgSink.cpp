#include "stdafx.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorEventDefs.h"
#include "HMEditorRoot.h"
#include "HMEditorCfgParam.h"
//
HMEditorWndMsg::HMEditorWndMsg( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam )
: m_hWnd(hWnd)
, m_message( message )
, m_wParam( wParam )
, m_lParam( lParam )
, m_lRes( 0 )
, m_bEatWndMsg( FALSE ) {
}
//
HMEditorWndMsg::~HMEditorWndMsg() {}
//
// the messages a read-only editor still consumes: mouse traffic that only
// moves the caret / selection, the wheel (scroll and Ctrl zoom alike),
// cursor and focus bookkeeping, and the three thread-posted private
// messages (GIF frames and caret blinking must stay alive). Everything
// else - keyboard, IME, the Ctrl+V / Ctrl+X key paths - never reaches the
// WMPs while the CfgParam read-only flag is set.
static BOOL _IsAllowedInReadOnly( UINT message ) {
	switch ( message ) {
	case WM_MOUSEMOVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_LBUTTONDBLCLK:
	case WM_MOUSEWHEEL:
	case WM_SETCURSOR:
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
	case WM_HMEDITOR_DRAWGIFTRIGGER:
	case WM_HMEDITOR_PHYCARET_BLINK1FRAME:
	case WM_HMEDITOR_PHYCARET_DRAW2ORIGIN:
		return TRUE;
	default:
		return FALSE;
	}
}
//
HMEditorWndMsgSink::HMEditorWndMsgSink( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ) {
}

HMEditorWndMsgSink::~HMEditorWndMsgSink() {
}

LRESULT HMEditorWndMsgSink::OnWndMsg( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, BOOL* pbEatWndMsg ) {
	HMEditorWndMsg wndMsg( hWnd, message, wParam, lParam );

	// read-only gate: drop the message before the broadcast and do NOT eat
	// it, so the host still gets it (its own context menu, accelerators...)
	if ( m_pEditorRoot->m_pEditorCfgParam->IsReadOnly() && !_IsAllowedInReadOnly( message ) ) {
		*pbEatWndMsg = FALSE;
		return 0;
	}

	Notify( HMEDITORWNDMSGSINK_EVENT_MSG, (LPARAM)&wndMsg );

	if ( wndMsg.m_bEatWndMsg ) {
		*pbEatWndMsg = TRUE;
		return wndMsg.m_lRes;
	} else {
		*pbEatWndMsg = FALSE;
	}
	return 0;
}
