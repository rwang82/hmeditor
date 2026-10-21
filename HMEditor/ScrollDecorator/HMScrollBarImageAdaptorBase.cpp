#include "stdafx.h"
#include "HMScrollBarImageAdaptorBase.h"
#include "HMScrollBar.h"
#include <assert.h>

HMScrollBarImageAdaptorBase::HMScrollBarImageAdaptorBase() {}

HMScrollBarImageAdaptorBase::~HMScrollBarImageAdaptorBase() {}

void HMScrollBarImageAdaptorBase::_GetBtnStartRect( RECT& rcBtnStart, HMScrollBar* pScrollBar ) {
	if ( !pScrollBar ) {
		assert( FALSE );
		return;
	}
	pScrollBar->_GetBtnStartRect( rcBtnStart );
}

void HMScrollBarImageAdaptorBase::_GetBtnEndRect( RECT& rcBtnEnd, HMScrollBar* pScrollBar ) {
	if ( !pScrollBar ) {
		assert( FALSE );
		return;
	}
	pScrollBar->_GetBtnEndRect( rcBtnEnd );
}

BOOL HMScrollBarImageAdaptorBase::_GetBtnThumbRect( RECT& rcBtnThumb, HMScrollBar* pScrollBar ) {
	if ( !pScrollBar ) {
		assert( FALSE );
		return FALSE;
	}
	return pScrollBar->_GetBtnThumbRect( rcBtnThumb );
}

void HMScrollBarImageAdaptorBase::_GetBkRect( RECT& rcBk, HMScrollBar* pScrollBar ) {
	if ( !pScrollBar ) {
		assert( FALSE );
		return;
	}
	rcBk = pScrollBar->m_rect;
}

HMScrollBarImageAdaptorBase::EBTNSTATETYPE HMScrollBarImageAdaptorBase::_GetBtnStartState( HMScrollBar* pScrollBar ) {
	if ( !pScrollBar ) {
		assert( FALSE );
		return EBTNSTATE_NOR;
	}
	
	if ( pScrollBar->m_eState == HMScrollBar::EHMSBSTATE_PRESS_BTN_START )
		return EBTNSTATE_PRE;
	else if ( ( pScrollBar->m_eState == HMScrollBar::EHMSBSTATE_INIT ) && ( pScrollBar->m_eMouseHoverPos == HMScrollBar::EMHOVERPOS_BTN_START ) )
		return EBTNSTATE_HOV;
	else
		return EBTNSTATE_NOR;

	assert( FALSE );
	return EBTNSTATE_NOR;
}

HMScrollBarImageAdaptorBase::EBTNSTATETYPE HMScrollBarImageAdaptorBase::_GetBtnEndState( HMScrollBar* pScrollBar ) {
	if ( !pScrollBar ) {
		assert( FALSE );
		return EBTNSTATE_NOR;
	}

	if ( pScrollBar->m_eState == HMScrollBar::EHMSBSTATE_PRESS_BTN_END )
		return EBTNSTATE_PRE;
	else if ( ( pScrollBar->m_eState == HMScrollBar::EHMSBSTATE_INIT ) && ( pScrollBar->m_eMouseHoverPos == HMScrollBar::EMHOVERPOS_BTN_END ) )
		return EBTNSTATE_HOV;
	else
		return EBTNSTATE_NOR;

	assert( FALSE );
	return EBTNSTATE_NOR;
}

HMScrollBarImageAdaptorBase::EBTNSTATETYPE HMScrollBarImageAdaptorBase::_GetBtnThumbState( HMScrollBar* pScrollBar ) {
	if ( !pScrollBar ) {
		assert( FALSE );
		return EBTNSTATE_NOR;
	}

	if ( pScrollBar->m_eState == HMScrollBar::EHMSBSTATE_PRESS_BTN_THUMB )
		return EBTNSTATE_PRE;
	else if ( ( pScrollBar->m_eState == HMScrollBar::EHMSBSTATE_INIT ) && ( pScrollBar->m_eMouseHoverPos == HMScrollBar::EMHOVERPOS_BTN_THUMB ) )
		return EBTNSTATE_HOV;
	else
		return EBTNSTATE_NOR;

	assert( FALSE );
	return EBTNSTATE_NOR;
}