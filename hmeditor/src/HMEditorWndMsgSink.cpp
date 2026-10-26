#include "stdafx.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorEventDefs.h"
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
HMEditorWndMsgSink::HMEditorWndMsgSink() {
}

HMEditorWndMsgSink::~HMEditorWndMsgSink() {
}

LRESULT HMEditorWndMsgSink::OnWndMsg( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, BOOL* pbEatWndMsg ) {
	HMEditorWndMsg wndMsg( hWnd, message, wParam, lParam );

	Notify( HMEDITORWNDMSGSINK_EVENT_MSG, (LPARAM)&wndMsg );

	if ( wndMsg.m_bEatWndMsg ) {
		*pbEatWndMsg = TRUE;
		return wndMsg.m_lRes;
	} else {
		*pbEatWndMsg = FALSE;
	}
	return 0;
}
