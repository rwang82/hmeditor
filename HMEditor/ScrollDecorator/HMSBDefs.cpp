#include "stdafx.h"
#include "HMSBDefs.h"

HMSBWndMsg::HMSBWndMsg( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam )
: m_hWnd( hWnd )
, m_message( message )
, m_wParam( wParam )
, m_lParam( lParam )
, m_lRes( 0 )
, m_bEatWndMsg( FALSE ) {

}

HMSBWndMsg::~HMSBWndMsg() {}