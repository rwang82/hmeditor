#include "stdafx.h"
#include "HMSBStatePressBtnThumb.h"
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
HMSBStatePressBtnThumb::HMSBStatePressBtnThumb( HMScrollBar* pScrollBar ) 
: HMSBStateBase( pScrollBar ) {
}

HMSBStatePressBtnThumb::~HMSBStatePressBtnThumb() {

}

void HMSBStatePressBtnThumb::OnWndMsg( HMSBWndMsg* pWndMsg ) {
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

void HMSBStatePressBtnThumb::_On_WM_LBUTTONDOWN( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_LBUTTONDOWN ) {
		assert( FALSE );
		return;
	}

	assert( FALSE );
}

void HMSBStatePressBtnThumb::_On_WM_LBUTTONUP( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_LBUTTONUP ) {
		assert( FALSE );
		return;
	}
	_SetLBtnDownPoint( NULL );
	_SetState( HMScrollBar::EHMSBSTATE_INIT );
}

void HMSBStatePressBtnThumb::_On_WM_MOUSEMOVE( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_MOUSEMOVE ) {
		assert( FALSE );
		return;
	}
	POINT ptMouseCur;
	POINT ptLBtnDown;
	int nLBtnDownPos;
	int nCurPosCalc;
	
	// ptMouseCur
	ptMouseCur.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptMouseCur.y = GET_Y_LPARAM( pWndMsg->m_lParam );
	//
	_CheckMouseHoverPos( ptMouseCur );
		
	// get ptLBtnDown
	if ( !_GetLBtnDownPoint( ptLBtnDown ) ) {
		assert( FALSE );
		return;
	}
	
	// get nLBtnDownPos
	nLBtnDownPos = _GetLBtnDownPos();
	
	// get nCurPosCalc
	if ( !_CalcCurPos( ptLBtnDown, ptMouseCur, nLBtnDownPos, nCurPosCalc ) )
		return;

	// set current position.
	m_pScrollBar->SetCurPos( nCurPosCalc, TRUE, TRUE );


}

BOOL HMSBStatePressBtnThumb::_CalcCurPos( POINT ptLBtnDown, POINT ptMouseCur, int nPosLBtnDown, int& nPosCurCalc ) {
	int nPosStart, nPosEnd;
	unsigned int uSpace;
	HMScrollBar::ENUMSCROLLTYPE eType;

	// get nPosStart nPosEnd.
	m_pScrollBar->GetRange( nPosStart, nPosEnd );
	// get uSpace.
	uSpace = _GetSpace();
	if ( uSpace == 0 ) {
		return FALSE;
	}
	// get eType
	eType = m_pScrollBar->GetType();

	switch ( eType )
	{
	case HMScrollBar::ESB_VERT:
		{
			int nMoveSpan;

			nMoveSpan = ptMouseCur.y - ptLBtnDown.y;
			nPosCurCalc = nPosLBtnDown + (nPosEnd - nPosStart)*(nMoveSpan)/(int)uSpace;
			nPosCurCalc = max( min ( nPosCurCalc, nPosEnd ), nPosStart );
			return TRUE;
		}
		break;
	case HMScrollBar::ESB_HORZ:
		{
			int nMoveSpan;

			nMoveSpan = ptMouseCur.x - ptLBtnDown.x;
			nPosCurCalc = nPosLBtnDown + (nPosEnd - nPosStart)*(nMoveSpan)/(int)uSpace;
			nPosCurCalc = max( min ( nPosCurCalc, nPosEnd ), nPosStart );
			return TRUE;
		}
		break;
	default:
		assert( FALSE );
		return FALSE;
		break;
	}
	
	assert( FALSE );
	return FALSE;
}

void HMSBStatePressBtnThumb::_On_WM_KILLFOCUS( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_KILLFOCUS ) {
		assert( FALSE );
		return;
	}
	_SetLBtnDownPoint( NULL );
	_SetState( HMScrollBar::EHMSBSTATE_INIT );
}


