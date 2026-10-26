#include "stdafx.h"
#include "HMSBStatePressBtnArrow.h"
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
HMSBStatePressBtnArrow::HMSBStatePressBtnArrow( HMScrollBar* pScrollBar, ENUMBTNARROWTYPE eBtnArrowType )
: HMSBStateBase( pScrollBar )
, m_eBtnArrowType( eBtnArrowType ) {

}

HMSBStatePressBtnArrow::~HMSBStatePressBtnArrow() {

}

void HMSBStatePressBtnArrow::OnWndMsg( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg ) {
		assert( FALSE );
		return;
	}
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
	default:
		break;
	}
}

void HMSBStatePressBtnArrow::_On_WM_LBUTTONDOWN( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_LBUTTONDOWN ) {
		assert( FALSE );
		return;
	}
	assert( FALSE );
}

void HMSBStatePressBtnArrow::_On_WM_LBUTTONUP( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_LBUTTONUP ) {
		assert( FALSE );
		return;
	}
	_SetLBtnDownPoint( NULL );
	_SetState( HMScrollBar::EHMSBSTATE_INIT );
}

void HMSBStatePressBtnArrow::_On_WM_MOUSEMOVE( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_MOUSEMOVE ) {
		assert( FALSE );
		return;
	}
	POINT ptCursor;

	ptCursor.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptCursor.y = GET_Y_LPARAM( pWndMsg->m_lParam );

	_CheckMouseHoverPos( ptCursor );
}

void HMSBStatePressBtnArrow::_On_WM_KILLFOCUS( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_KILLFOCUS ) {
		assert( FALSE );
		return;
	}
	_SetLBtnDownPoint( NULL );
	_SetState( HMScrollBar::EHMSBSTATE_INIT );
}



