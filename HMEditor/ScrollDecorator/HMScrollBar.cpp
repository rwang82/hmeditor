#include "stdafx.h"
#include "HMScrollBar.h"
#include "HMSBStateInit.h"
#include "HMSBStatePressBtnArrow.h"
#include "HMSBStatePressBtnThumb.h"
#include "HMScrollBarImageAdaptorBase.h"
#include "HMSBDefs.h"
#include "FuncPack.h"
#include <assert.h>
//
#define HMSBFLAG_NONE ( 0x00000000 )
#define HMSBFLAG_VISIBLE ( 0x00000001 )
//
#define HMSB_THUMB_THICK_MIN (16)
//
HMSBStateBase::HMSBStateBase( HMScrollBar* pScrollBar ) 
: m_pScrollBar( pScrollBar ){
}

HMSBStateBase::~HMSBStateBase() {

}

void HMSBStateBase::_GetBtnStartRect( RECT& rectDest ) {
	m_pScrollBar->_GetBtnStartRect( rectDest );
}

void HMSBStateBase::_GetBtnEndRect( RECT& rectDest ) {
	m_pScrollBar->_GetBtnEndRect( rectDest );
}

BOOL HMSBStateBase::_GetBtnThumbRect( RECT& rectDest ) {
	return m_pScrollBar->_GetBtnThumbRect( rectDest );
}

BOOL HMSBStateBase::_GetBlankStartRect( RECT& rectDest ) {
	return m_pScrollBar->_GetBlankStartRect( rectDest );
}

BOOL HMSBStateBase::_GetBlankEndRect( RECT& rectDest ) {
	return m_pScrollBar->_GetBlankEndRect( rectDest );
}

void HMSBStateBase::_SetLBtnDownPoint( const POINT* pPtLBtnDown ) {
	if ( !m_pScrollBar ) {
		assert( FALSE );
		return;
	}
	m_pScrollBar->_SetLBtnDownPoint( pPtLBtnDown );
}

BOOL HMSBStateBase::_GetLBtnDownPoint( POINT& ptLBtnDown ) {
	if ( !m_pScrollBar ) {
		assert( FALSE );
		return TRUE;
	}
	return m_pScrollBar->_GetLBtnDownPoint( ptLBtnDown );
}

int HMSBStateBase::_GetState() {
	return m_pScrollBar->_GetState(); 
}

BOOL HMSBStateBase::_SetState( int eState ) {
	return m_pScrollBar->_SetState( (HMScrollBar::ENUMHMSBSTATE)eState );
}

int HMSBStateBase::_GetLBtnDownPos()  {
	return m_pScrollBar->_GetLBtnDownPos();
}

unsigned int HMSBStateBase::_GetSpace() {
	return m_pScrollBar->_GetSpace();
}

void HMSBStateBase::_CheckMouseHoverPos( POINT ptCursor ) {
	m_pScrollBar->_CheckMouseHoverPos( ptCursor );
}

void HMSBStateBase::_NotifyLBtnDown( ENUMSBDISTRICT eDistrict ) {
	m_pScrollBar->_NotifyLBtnDown( eDistrict );
}

//
HMScrollBar::HMScrollBar( ENUMSCROLLTYPE eType )
: m_hWndAttached( NULL )
, m_eScrollType( eType )
, m_uBtnStartThick( 10 )
, m_uBtnEndThick( 10 )
, m_uBtnThumbThick( 40 )
, m_nStartPos( 0 )
, m_nEndPos( 100 )
, m_nCurPos( 50 )
, m_nLBtnDownPosMark( 0 )
, m_uWidthRaw( 10 )
, m_uFlag( HMSBFLAG_VISIBLE )
, m_eState( EHMSBSTATE_INIT )
, m_pPtLBtnDown( NULL )
, m_idSPCCBase( SPCCID_INVALID )
, m_eMouseHoverPos( EMHOVERPOS_NONE )
, m_pImageAdaptor( NULL )
, m_idSBSCCBase( SBSCCID_INVALID )
, m_idSBLBDCBase( SBLBDCID_INVALID ) {
	memset( &m_rect, 0, sizeof(RECT) );

	m_aryStateProcessors[ EHMSBSTATE_INIT ] = new HMSBStateInit( this );
	m_aryStateProcessors[ EHMSBSTATE_PRESS_BTN_START ] = new HMSBStatePressBtnArrow( this, HMSBStatePressBtnArrow::EBTNARROW_START );
	m_aryStateProcessors[ EHMSBSTATE_PRESS_BTN_END ] = new HMSBStatePressBtnArrow( this, HMSBStatePressBtnArrow::EBTNARROW_END );
	m_aryStateProcessors[ EHMSBSTATE_PRESS_BTN_THUMB ] = new HMSBStatePressBtnThumb( this );
}

HMScrollBar::~HMScrollBar() {
	unsigned int uHMSBStateIndex;

	for ( uHMSBStateIndex = 0; uHMSBStateIndex<EHMSBSTATE_COUNT; ++uHMSBStateIndex ) {
		delete m_aryStateProcessors[ uHMSBStateIndex ];
		m_aryStateProcessors[ uHMSBStateIndex ] = NULL;
	}
	
	if ( m_pPtLBtnDown ) {
		delete m_pPtLBtnDown;
		m_pPtLBtnDown = NULL;
	}

	_ClearAllSPCCItem();

	_ClearAllSBSCCItem();
}

void HMScrollBar::SetVisible( BOOL bVisible ) {
	if ( bVisible ) {
		m_uFlag |= HMSBFLAG_VISIBLE;
	} else {
		m_uFlag &= ~HMSBFLAG_VISIBLE;
	}
}

BOOL HMScrollBar::IsVisible() {
	return (m_uFlag & HMSBFLAG_VISIBLE);
}

HMScrollBarImageAdaptorBase* HMScrollBar::SetImageAdaptor( HMScrollBarImageAdaptorBase* pImageAdaptorNew ) {
	HMScrollBarImageAdaptorBase* pImageAdaptorOld = NULL;

	pImageAdaptorOld = m_pImageAdaptor;
	m_pImageAdaptor = pImageAdaptorNew;

	return pImageAdaptorOld;
}

void HMScrollBar::AttachWindow( HWND hWnd ) {
	m_hWndAttached = hWnd;
}

void HMScrollBar::Move( int X, int Y, int nWidth, int nHeight, BOOL bRepaint ) {
	if ( !m_hWndAttached )
		return;
	if ( ( m_rect.left == X ) && ( m_rect.right == ( X + nWidth ) )
		&& ( m_rect.top == Y ) && ( m_rect.bottom == ( Y + nHeight ) ) )
		return;

	//
	::SetRect( &m_rect, X, Y, X + nWidth, Y + nHeight );

	if ( bRepaint )  {
		HDC hDC;
		
		hDC = ::GetDC( m_hWndAttached );
		CFuncPack fpkReleaseDC( ::ReleaseDC, m_hWndAttached, hDC );
		// draw
		this->Draw( hDC, m_rect );
	}
}

void HMScrollBar::GetRect( RECT& rect ) {
	rect = m_rect;
}

void HMScrollBar::OnWndMsg( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg ) {
		assert( FALSE );
		return;
	}
	if ( m_eState >= EHMSBSTATE_COUNT ) {
		assert( FALSE );
		return;
	}
	m_aryStateProcessors[ m_eState ]->OnWndMsg( pWndMsg );
}

BOOL HMScrollBar::SetRange( int nStartPos, int nEndPos ) {
	m_nStartPos = nStartPos;
	m_nEndPos = nEndPos;
	return TRUE;
}

BOOL HMScrollBar::SetCurPos( int nCurPos, BOOL bRePaint, BOOL bNotify2OutSide ) {
	//
	if ( !_IsPosInRange( nCurPos ) )
		return FALSE;
	//if ( m_nCurPos == nCurPos )
	//	return TRUE;
	//
	m_nCurPos = nCurPos;
	//
	if ( bRePaint ) {
		HDC hDC;

		hDC = ::GetDC( m_hWndAttached );
		Draw( hDC, m_rect );
		::ReleaseDC( m_hWndAttached, hDC );
	}
	//
	if ( bNotify2OutSide ) {
		_NotifyCurPosChange();
	}

	return TRUE;
}

void HMScrollBar::_CheckMouseHoverPos( POINT ptCursor ) {
	RECT rcBtnStart;
	RECT rcBtnEnd;
	RECT rcBtnThumb;

	//
	_GetBtnStartRect( rcBtnStart );
	_GetBtnEndRect( rcBtnEnd );
	_GetBtnThumbRect( rcBtnThumb );
	
	// check 
	if ( ::PtInRect( &rcBtnStart, ptCursor ) ) {
		_SetMouseHoverPos( HMScrollBar::EMHOVERPOS_BTN_START );
		return;
	} else if ( ::PtInRect( &rcBtnEnd, ptCursor ) ) {
		_SetMouseHoverPos( HMScrollBar::EMHOVERPOS_BTN_END );
		return;
	} else if ( ::PtInRect( &rcBtnThumb, ptCursor ) ) {
		_SetMouseHoverPos( HMScrollBar::EMHOVERPOS_BTN_THUMB );
		return;
	} else {
		_SetMouseHoverPos( HMScrollBar::EMHOVERPOS_NONE );
		return;
	}
}

void HMScrollBar::_SetMouseHoverPos( ENUMMOUSEHOVERPOS eMouseHoverPos ) {
	ENUMMOUSEHOVERPOS eMouseHoverPosOld;

	eMouseHoverPosOld = m_eMouseHoverPos;
	m_eMouseHoverPos = eMouseHoverPos;

	if ( eMouseHoverPosOld != m_eMouseHoverPos ) {
		Update2Wnd();
	}
}

void HMScrollBar::_NotifyCurPosChange() {
	spccid2item_map_type::iterator itSPCC, iendSPCC;
	SPCCItem* pSPCCItem = NULL;

	iendSPCC = m_mapSPCCId2Item.end();
	for ( itSPCC = m_mapSPCCId2Item.begin(); itSPCC!=iendSPCC; ++itSPCC ) {
		pSPCCItem = itSPCC->second;
		pSPCCItem->m_pfnSPCCProc( this, m_nCurPos, pSPCCItem->m_pSPCCParam );
	}
}

void HMScrollBar::_NotifyStateChange( ENUMHMSBSTATE eStateNew, ENUMHMSBSTATE eStateOld ) {
	sbsccid2item_map_type::iterator itSBSCC, iendSBSCC;
	SBSCCItem* pSBSCCItem = NULL;

	iendSBSCC = m_mapSBSCCId2Item.end();
	for ( itSBSCC = m_mapSBSCCId2Item.begin(); itSBSCC!=iendSBSCC; ++itSBSCC ) {
		pSBSCCItem = itSBSCC->second;
		pSBSCCItem->m_pfnSBSCCProc( this, eStateNew, eStateOld, pSBSCCItem->m_pSBSCCParam );
	}
}

BOOL HMScrollBar::_HasSBSCCItem( sbscc_id_type idSBSCC ) const {
	sbsccid2item_map_type::const_iterator citSBSCC;

	citSBSCC = m_mapSBSCCId2Item.find( idSBSCC );
	return citSBSCC != m_mapSBSCCId2Item.end();
}

void HMScrollBar::_ClearAllSBSCCItem() {
	sbsccid2item_map_type::iterator itSBSCC, iendSBSCC;
	SBSCCItem* pSBSCCItem = NULL;

	iendSBSCC = m_mapSBSCCId2Item.end();
	for ( itSBSCC = m_mapSBSCCId2Item.begin(); itSBSCC!=iendSBSCC; ++itSBSCC ) {
		pSBSCCItem = itSBSCC->second;
		if ( pSBSCCItem )
			delete pSBSCCItem;
		pSBSCCItem = NULL;
	}
	m_mapSBSCCId2Item.clear();
}


void HMScrollBar::_ClearAllSPCCItem() {
	spccid2item_map_type::iterator itId2Item, iendId2Item;
	SPCCItem* pSPCCItem = NULL;

	iendId2Item = m_mapSPCCId2Item.end();
	for ( itId2Item = m_mapSPCCId2Item.begin(); itId2Item!=iendId2Item; ++itId2Item ) {
		pSPCCItem = itId2Item->second;
		if ( pSPCCItem )
			delete pSPCCItem;
		pSPCCItem = NULL;
	}
	m_mapSPCCId2Item.clear();
}

HMScrollBar::sbscc_id_type HMScrollBar::RegSBSCCItem( pfnSBStateChangeCallbackType pfnSBSCCProc, void* pSBSCCParam ) {
	if ( !pfnSBSCCProc )
		return SBSCCID_INVALID;
	sbscc_id_type newSBSCCId;
	SBSCCItem* pSBSCCItemNew = NULL;

	newSBSCCId = ( ++m_idSBSCCBase );
	pSBSCCItemNew = new SBSCCItem;
	pSBSCCItemNew->m_pfnSBSCCProc = pfnSBSCCProc;
	pSBSCCItemNew->m_pSBSCCParam = pSBSCCParam;
	assert( !_HasSBSCCItem( newSBSCCId ) );
	m_mapSBSCCId2Item[ newSBSCCId ] = pSBSCCItemNew;

	return newSBSCCId;
}

void HMScrollBar::UnRegSBSCCItem( sbscc_id_type idSBSCC ) {
	sbsccid2item_map_type::iterator itId2Item, iendId2Item;
	SBSCCItem* pSBSCCItem = NULL;

	itId2Item = m_mapSBSCCId2Item.find( idSBSCC );
	if ( itId2Item == m_mapSBSCCId2Item.end() )
		return;
	pSBSCCItem = itId2Item->second;
	//
	if ( !pSBSCCItem ) {
		assert( FALSE );
		return;
	}
	delete pSBSCCItem;
	pSBSCCItem = NULL;
	m_mapSBSCCId2Item.erase( itId2Item );
}

HMScrollBar::spcc_id_type HMScrollBar::RegSPCCItem( pfnScrollPosChangeCallbackType pfnSPCCProc, void* pSPCCParam ) {
	if ( !pfnSPCCProc )
		return SPCCID_INVALID;
	spcc_id_type newSPCCId;
	SPCCItem* pSPCCItemNew = NULL;

	newSPCCId = ( ++m_idSPCCBase );
	pSPCCItemNew = new SPCCItem;
	pSPCCItemNew->m_pfnSPCCProc = pfnSPCCProc;
	pSPCCItemNew->m_pSPCCParam = pSPCCParam;
	assert( !_HasSPCCItem( newSPCCId ) );
	m_mapSPCCId2Item[ newSPCCId ] = pSPCCItemNew;

	return newSPCCId;
}

void HMScrollBar::UnRegSPCCItem( spcc_id_type idSPCC ) {
	spccid2item_map_type::iterator itId2Item, iendId2Item;
	SPCCItem* pSPCCItem = NULL;

	itId2Item = m_mapSPCCId2Item.find( idSPCC );
	if ( itId2Item == m_mapSPCCId2Item.end() )
		return;
	pSPCCItem = itId2Item->second;
	//
	if ( !pSPCCItem ) {
		assert( FALSE );
		return;
	}
	delete pSPCCItem;
	pSPCCItem = NULL;
	m_mapSPCCId2Item.erase( itId2Item );
}

BOOL HMScrollBar::_HasSPCCItem( spcc_id_type idSPCC ) const {
	if ( m_mapSPCCId2Item.size() == 0 )
		return FALSE;
	return m_mapSPCCId2Item.find( idSPCC ) != m_mapSPCCId2Item.end();
}

HMScrollBar::sblbdc_id_type HMScrollBar::RegSBLBDCItem( pfnSBLBtnDownCallbackType pfnSBLBDCProc, void* pSBLBDCParam ) {
	if ( !pfnSBLBDCProc ) {
		assert( FALSE );
		return SBLBDCID_INVALID;
	}
	sblbdc_id_type newSBLBDCId;
	SBLBDCItem* pSBLBDCItemNew = NULL;

	newSBLBDCId = (++m_idSBLBDCBase);
	pSBLBDCItemNew = new SBLBDCItem();
	pSBLBDCItemNew->m_pfnSBLBDCProc = pfnSBLBDCProc;
	pSBLBDCItemNew->m_pSBLBDCParam = pSBLBDCParam;
	m_mapSBLBDCId2Item[ newSBLBDCId ] = pSBLBDCItemNew;

	return newSBLBDCId;
}

void HMScrollBar::UnRegSBLBDCItem( sblbdc_id_type idSBLBDC ) {
	if ( m_mapSBLBDCId2Item.size() == 0 )
		return;
	sblbdcid2item_map_type::iterator itSBLBDCId2Item;
	SBLBDCItem* pSBLBDCItem = NULL;

	itSBLBDCId2Item = m_mapSBLBDCId2Item.find( idSBLBDC );
	if ( itSBLBDCId2Item == m_mapSBLBDCId2Item.end() )
		return;
	pSBLBDCItem = itSBLBDCId2Item->second;
	if ( pSBLBDCItem ) {
		delete pSBLBDCItem;
		pSBLBDCItem = NULL;
	}
	m_mapSBLBDCId2Item.erase( itSBLBDCId2Item );
}

void HMScrollBar::_ClearAllSBLBDCItem() {
	sblbdcid2item_map_type::iterator itSBLBDCId2Item, iendSBLBDCId2Item;
	SBLBDCItem* pSBLBDCItem = NULL;

	iendSBLBDCId2Item = m_mapSBLBDCId2Item.end();
	for ( itSBLBDCId2Item = m_mapSBLBDCId2Item.begin(); itSBLBDCId2Item!=iendSBLBDCId2Item; ++itSBLBDCId2Item ) {
		pSBLBDCItem = itSBLBDCId2Item->second;
		if ( pSBLBDCItem ) {
			delete pSBLBDCItem;
			pSBLBDCItem = NULL;
		}
	}
	m_mapSBLBDCId2Item.clear();
}

void HMScrollBar::_NotifyLBtnDown( ENUMSBDISTRICT eDistrictLBtnDown ) {
	sblbdcid2item_map_type::iterator itSBLBDCId2Item, iendSBLBDCId2Item;
	SBLBDCItem* pSBLBDCItem = NULL;

	iendSBLBDCId2Item = m_mapSBLBDCId2Item.end();
	for ( itSBLBDCId2Item = m_mapSBLBDCId2Item.begin(); itSBLBDCId2Item!=iendSBLBDCId2Item; ++itSBLBDCId2Item ) {
		pSBLBDCItem = itSBLBDCId2Item->second;
		if ( pSBLBDCItem ) {
			pSBLBDCItem->m_pfnSBLBDCProc( this, eDistrictLBtnDown, pSBLBDCItem->m_pSBLBDCParam );
		}
	}
}

BOOL HMScrollBar::_IsPosInRange( int nPosTest )  const {
	if ( m_nStartPos < m_nEndPos ) {
		return ( nPosTest >= m_nStartPos ) && ( nPosTest <= m_nEndPos );
	} else {
		return ( nPosTest >= m_nEndPos ) && ( nPosTest <= m_nStartPos );
	}

	assert( FALSE );
	return FALSE;
}

BOOL HMScrollBar::_GetBlankStartRect( RECT& rcBlankStart ) {
	switch ( m_eScrollType )
	{
	case ESB_VERT:
		{
			unsigned int uSpace;

			uSpace = _GetSpace();
			if ( uSpace == 0 )
				return FALSE;
			if ( !_IsPosInRange( m_nCurPos ) )
				return FALSE;
			
			rcBlankStart.left = m_rect.left;
			rcBlankStart.right = m_rect.right;
			rcBlankStart.top = m_rect.top + m_uBtnStartThick;
			rcBlankStart.bottom = m_rect.top + m_uBtnStartThick 
				+ ( ( m_nEndPos - m_nStartPos ) == 0 ? 0 : uSpace * ( m_nCurPos - m_nStartPos ) / ( m_nEndPos - m_nStartPos ) );
			return rcBlankStart.top < rcBlankStart.bottom;
		}
		break;
	case ESB_HORZ:
		{
			unsigned int uSpace;

			uSpace = _GetSpace();
			if ( uSpace == 0 )
				return FALSE;
			if ( !_IsPosInRange( m_nCurPos ) )
				return FALSE;

			rcBlankStart.top = m_rect.top;
			rcBlankStart.bottom = m_rect.bottom;
			rcBlankStart.left = m_rect.left + m_uBtnStartThick;
			rcBlankStart.right = m_rect.left + m_uBtnStartThick
				+ ( ( m_nEndPos - m_nStartPos ) == 0 ? 0 : uSpace * ( m_nCurPos - m_nStartPos ) / ( m_nEndPos - m_nStartPos ) );
			return rcBlankStart.left < rcBlankStart.right;
		}
		break;
	default:
		break;
	}

	assert( FALSE );
	return FALSE;
}

BOOL HMScrollBar::_GetBlankEndRect( RECT& rcBlankEnd ) {
	switch ( m_eScrollType )
	{
	case ESB_VERT:
		{
			unsigned int uSpace;

			uSpace = _GetSpace();
			if ( uSpace == 0 )
				return FALSE;
			if ( !_IsPosInRange( m_nCurPos ) )
				return FALSE;

			rcBlankEnd.left = m_rect.left;
			rcBlankEnd.right = m_rect.right;
			rcBlankEnd.top = m_rect.top + m_uBtnStartThick 
				+ ( ( m_nEndPos - m_nStartPos ) == 0 ? 0 : uSpace * ( m_nCurPos - m_nStartPos ) / ( m_nEndPos - m_nStartPos ) );
			rcBlankEnd.bottom = m_rect.bottom - m_uBtnEndThick;
			return rcBlankEnd.top < rcBlankEnd.bottom;
		}
		break;
	case ESB_HORZ:
		{
			unsigned int uSpace;

			uSpace = _GetSpace();
			if ( uSpace == 0 )
				return FALSE;
			if ( !_IsPosInRange( m_nCurPos ) )
				return FALSE;

			rcBlankEnd.top = m_rect.top;
			rcBlankEnd.bottom = m_rect.bottom;
			rcBlankEnd.left = m_rect.left + m_uBtnStartThick
				+ ( ( m_nEndPos - m_nStartPos ) == 0 ? 0 : uSpace * ( m_nCurPos - m_nStartPos ) / ( m_nEndPos - m_nStartPos ) );
			rcBlankEnd.right = m_rect.right - m_uBtnEndThick;
			return rcBlankEnd.left < rcBlankEnd.right;
		}
		break;
	default:
		break;
	}

	assert( FALSE );
	return FALSE;
}

void HMScrollBar::_GetBtnStartRect( RECT& rcBtnStart ) {
	switch ( m_eScrollType )
	{
	case ESB_VERT:
		{
			rcBtnStart.left = m_rect.left;
			rcBtnStart.right = m_rect.right;
			rcBtnStart.top = m_rect.top;
			rcBtnStart.bottom = m_rect.top + m_uBtnStartThick;
			return;
		}
		break;
	case ESB_HORZ:
		{
			rcBtnStart.top = m_rect.top;
			rcBtnStart.bottom = m_rect.bottom;
			rcBtnStart.left = m_rect.left;
			rcBtnStart.right = m_rect.left + m_uBtnStartThick;
			return;
		}
		break;
	default:
		break;
	}

	assert( FALSE );
}

void HMScrollBar::_GetBtnEndRect( RECT& rcBtnEnd ) {
	switch ( m_eScrollType )
	{
	case ESB_VERT:
		{
			rcBtnEnd.left = m_rect.left;
			rcBtnEnd.right = m_rect.right;
			rcBtnEnd.bottom = m_rect.bottom;
			rcBtnEnd.top = m_rect.bottom - m_uBtnEndThick;
			return;
		}
		break;
	case ESB_HORZ:
		{
			rcBtnEnd.top = m_rect.top;
			rcBtnEnd.bottom = m_rect.bottom;
			rcBtnEnd.right = m_rect.right;
			rcBtnEnd.left = m_rect.right - m_uBtnEndThick;
			return;
		}
		break;
	default:
		break;
	}
	assert( FALSE );
}

BOOL HMScrollBar::_GetBtnThumbRect( RECT& rcBtnThumb ) {
	switch ( m_eScrollType )
	{
	case ESB_VERT:
		{
			unsigned int uSpace;

			uSpace = _GetSpace();
			if ( uSpace == 0 )
				return FALSE;
			if ( !_IsPosInRange( m_nCurPos ) )
				return FALSE;
			
			rcBtnThumb.left = m_rect.left;
			rcBtnThumb.right = m_rect.right;
			rcBtnThumb.top = m_rect.top + m_uBtnStartThick 
				+ ( ( m_nEndPos - m_nStartPos ) == 0 ? 0 : uSpace * ( m_nCurPos - m_nStartPos ) / ( m_nEndPos - m_nStartPos ) );
			rcBtnThumb.bottom = rcBtnThumb.top + m_uBtnThumbThick;

			return TRUE;
		}
		break;
	case ESB_HORZ:
		{
			unsigned int uSpace;

			uSpace = _GetSpace();
			if ( uSpace == 0 )
				return FALSE;
			if ( !_IsPosInRange( m_nCurPos ) )
				return FALSE;

			rcBtnThumb.top = m_rect.top;
			rcBtnThumb.bottom = m_rect.bottom;
			rcBtnThumb.left = m_rect.left + m_uBtnStartThick + uSpace * ( m_nCurPos - m_nStartPos ) / ( m_nEndPos - m_nStartPos );
			rcBtnThumb.right = rcBtnThumb.left + m_uBtnThumbThick;

			return TRUE;
		}
		break;
	default:
		break;
	}
	assert( FALSE );
	return FALSE;
}

void HMScrollBar::_MarkLBtnDownPos() {
	m_nLBtnDownPosMark = m_nCurPos;
}

void HMScrollBar::_SetLBtnDownPoint( const POINT* pPtLBtnDown ) {
	if ( pPtLBtnDown ) {
		if ( !m_pPtLBtnDown ) {
			m_pPtLBtnDown = new POINT;
		}
		m_pPtLBtnDown->x = pPtLBtnDown->x;
		m_pPtLBtnDown->y = pPtLBtnDown->y;
		_MarkLBtnDownPos();
	} else {
		if ( m_pPtLBtnDown )  {
			delete m_pPtLBtnDown;
			m_pPtLBtnDown = NULL;
		}
	}
}

BOOL HMScrollBar::_GetLBtnDownPoint( POINT& ptLBtnDown ) {
	if ( !m_pPtLBtnDown ) 
		return FALSE;
	
	ptLBtnDown.x = m_pPtLBtnDown->x;
	ptLBtnDown.y = m_pPtLBtnDown->y;
	return TRUE;
}

BOOL HMScrollBar::_SetState( ENUMHMSBSTATE eState ) {
	ENUMHMSBSTATE eStateOld;

	eStateOld = m_eState;
	// check data integrity
	switch ( eState )
	{
	case EHMSBSTATE_INIT:
		{
			if ( m_pPtLBtnDown ) {
				assert( FALSE );
				return FALSE;
			}
			
		}
		break;
	case EHMSBSTATE_PRESS_BTN_START:
		{
			if ( !m_pPtLBtnDown ) {
				assert( FALSE );
				return FALSE;
			}
			if ( m_eState != EHMSBSTATE_INIT ) {
				assert( FALSE );
				return FALSE;
			}
		}
		break;
	case EHMSBSTATE_PRESS_BTN_END:
		{
			if ( !m_pPtLBtnDown ) {
				assert( FALSE );
				return FALSE;
			}
			if ( m_eState != EHMSBSTATE_INIT ) {
				assert( FALSE );
				return FALSE;
			}
		}
		break;
	case EHMSBSTATE_PRESS_BTN_THUMB:
		{
			if ( !m_pPtLBtnDown ) {
				assert( FALSE );
				return FALSE;
			}
			if ( m_eState != EHMSBSTATE_INIT ) {
				assert( FALSE );
				return FALSE;
			}
		}
		break;
	default:
		{
			assert( FALSE );
			return FALSE;
		}
		break;
	}

	m_eState = eState;
	if ( eStateOld != m_eState ) {
		_NotifyStateChange( m_eState, eStateOld );
		Update2Wnd();
	}

	return TRUE;
}

unsigned int HMScrollBar::_GetSpace() {
	switch ( m_eScrollType )
	{
	case ESB_VERT:
		{
			if ( m_rect.bottom - m_rect.top <= 0 )
				return 0;
			if ( ( m_rect.bottom - m_rect.top ) < ( m_uBtnStartThick + m_uBtnEndThick + m_uBtnThumbThick ) )
				return 0;
			return ( m_rect.bottom - m_rect.top ) - ( m_uBtnStartThick + m_uBtnEndThick + m_uBtnThumbThick );
		}
		break;
	case ESB_HORZ:
		{
			if ( m_rect.right - m_rect.left <= 0 )
				return 0;
			if ( ( m_rect.right - m_rect.left ) < ( m_uBtnStartThick + m_uBtnEndThick + m_uBtnThumbThick ) )
				return 0;
			return ( m_rect.right - m_rect.left ) - ( m_uBtnStartThick + m_uBtnEndThick + m_uBtnThumbThick );			
		}
		break;
	default:
		assert( FALSE );
		break;
	}

	assert( FALSE );
	return 0;
}

BOOL HMScrollBar::SetBtnThumbThick( unsigned int uThumbBtnThick, BOOL bRepaint ) {
	if ( m_rect.bottom - m_rect.top <= 0 )
		return FALSE;
	if ( ( m_rect.bottom - m_rect.top ) <= m_uBtnStartThick + m_uBtnEndThick ) {
		assert( FALSE );
		return FALSE;
	}
	if ( ( m_rect.bottom - m_rect.top - m_uBtnStartThick - m_uBtnEndThick ) < uThumbBtnThick ) {
		assert( FALSE );
		return FALSE;
	}

	m_uBtnThumbThick = max( uThumbBtnThick, HMSB_THUMB_THICK_MIN );

	if ( bRepaint ) {
		Update2Wnd();
	}
	return uThumbBtnThick >= HMSB_THUMB_THICK_MIN;
}

void HMScrollBar::Update2Wnd() {
	HDC hDC;

	hDC = ::GetDC( m_hWndAttached );
	Draw( hDC, m_rect );
	::ReleaseDC( m_hWndAttached, hDC );
}

void HMScrollBar::Draw( HDC hDC, const RECT& rectInWndNeedUpdate ) {
	if ( !(m_uFlag & HMSBFLAG_VISIBLE) )
		return;
	if ( !m_pImageAdaptor ) {
		return;
	}
	m_pImageAdaptor->DrawScrollBar( hDC, this );

	return;
}