#include "stdafx.h"
#include "HMSBStateInit.h"
#include "HMSBDefs.h"
#include <assert.h>
//
#ifndef GET_X_LPARAM
#	define GET_X_LPARAM( lParam ) (INT16)LOWORD( lParam )
#endif //GET_X_LPARAM
//
#ifndef GET_Y_LPARAM
#	define GET_Y_LPARAM( lParam ) (INT16)HIWORD( lParam )
#endif //GET_Y_LPARAM
//
HMSBStateInit::HMSBStateInit( HMScrollBar* pScrollBar )
: HMSBStateBase( pScrollBar ) {
}

HMSBStateInit::~HMSBStateInit() {

}

void HMSBStateInit::OnWndMsg(  HMSBWndMsg* pWndMsg ) {
	switch ( pWndMsg->m_message )
	{
	case WM_LBUTTONDOWN:
		{
			_On_WM_LBUTTONDOWN( pWndMsg );
		}
		break;
	case WM_LBUTTONUP:
		{
			_On_WM_LBUTTONUP( pWndMsg );
		}
		break;
	case WM_MOUSEMOVE:
		{
			_On_WM_MOUSEMOVE( pWndMsg );
		}
		break;
	case WM_KILLFOCUS:
		{
			_On_WM_KILLFOCUS( pWndMsg );
		}
		break;
	case WM_SETCURSOR:
		{
			_On_WM_SETCURSOR( pWndMsg );
		}
		break;
	default:
		break;
	}
}

void HMSBStateInit::_On_WM_SETCURSOR( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_SETCURSOR ) {
		assert( FALSE );
		return;
	}
	POINT ptInScreen;
	POINT ptInClient;
	RECT rcSB;

	if ( !::GetCursorPos( &ptInScreen ) ) {
		return;
	}
	ptInClient = ptInScreen;
	::ScreenToClient( pWndMsg->m_hWnd, &ptInClient );
	m_pScrollBar->GetRect( rcSB );
	if ( !PtInRect( &rcSB, ptInClient ) )
		return;
	
	::SetCursor( ::LoadCursor( NULL, IDC_ARROW ) ) ;
	pWndMsg->m_bEatWndMsg = TRUE;
	pWndMsg->m_lRes = TRUE;
}

void HMSBStateInit::_On_WM_LBUTTONDOWN( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_LBUTTONDOWN ) {
		assert( FALSE );
		return;
	}
	POINT ptLBtnDown;
	RECT rcBtnStart;
	RECT rcBtnEnd;
	RECT rcBtnThumb;

	ptLBtnDown.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptLBtnDown.y = GET_Y_LPARAM( pWndMsg->m_lParam );
	_GetBtnStartRect( rcBtnStart );
	_GetBtnEndRect( rcBtnEnd );
	_GetBtnThumbRect( rcBtnThumb );
	//
	_SetLBtnDownPoint( &ptLBtnDown );

	// check if need enter other state.
	if ( ::PtInRect( &rcBtnStart, ptLBtnDown ) ) {
		_SetState( HMScrollBar::EHMSBSTATE_PRESS_BTN_START );
		_NotifyLBtnDown( ESBDISTRICT_START_BUTTON );
		return;
	} else if ( ::PtInRect( &rcBtnEnd, ptLBtnDown ) ) {
		_SetState( HMScrollBar::EHMSBSTATE_PRESS_BTN_END );
		_NotifyLBtnDown( ESBDISTRICT_END_BUTTON );
		return;
	} else if ( ::PtInRect( &rcBtnThumb, ptLBtnDown ) ) {
		_SetState( HMScrollBar::EHMSBSTATE_PRESS_BTN_THUMB );
		_NotifyLBtnDown( ESBDISTRICT_THUMB );
		return;
	} 
	
	//
	RECT rcBlankStart;
	RECT rcBlankEnd;
	if ( _GetBlankStartRect( rcBlankStart ) ) {
		if ( ::PtInRect( &rcBlankStart, ptLBtnDown ) ) {
			_NotifyLBtnDown( ESBDISTRICT_START_BLANK );
			return;
		}
	}
	if ( _GetBlankEndRect( rcBlankEnd ) ) {
		if ( ::PtInRect( &rcBlankEnd, ptLBtnDown ) ) {
			_NotifyLBtnDown( ESBDISTRICT_END_BLANK );
			return;
		}
	}

}

void HMSBStateInit::_On_WM_LBUTTONUP( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_LBUTTONUP ) {
		assert( FALSE );
		return;
	}
	_SetLBtnDownPoint( NULL );
}

void HMSBStateInit::_On_WM_MOUSEMOVE( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_MOUSEMOVE ) {
		assert( FALSE );
		return;
	}
	POINT ptCursor;
	
	ptCursor.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptCursor.y = GET_Y_LPARAM( pWndMsg->m_lParam );

	_CheckMouseHoverPos( ptCursor );
}

void HMSBStateInit::_On_WM_KILLFOCUS( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_KILLFOCUS ) {
		assert( FALSE );
		return;
	}
	_SetLBtnDownPoint( NULL );
}

