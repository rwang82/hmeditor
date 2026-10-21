#include "stdafx.h"
#include "StuffObjBase.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorLayoutEngine.h"
#include <assert.h>
#include "PositionObj.h"
#include "FuncPack.h"
#include "Json/json.h"

StuffObjBase::StuffObjBase()
: m_idStuffObj( _allocateId() )
{}

StuffObjBase::~StuffObjBase() {}

unsigned int StuffObjBase::_allocateId() {
	static unsigned int s_idBase = STUFFOBJID_BEGIN;

	return ++s_idBase;
}

StuffSegmentLocationInfo* StuffObjBase::GetSSLInfo( unsigned int uIndexSSLInfo ) {
	if ( uIndexSSLInfo >= m_containerSLInfo.size() )
		return NULL;
	return m_containerSLInfo[ uIndexSSLInfo ];
}

const StuffSegmentLocationInfo* StuffObjBase::GetSSLInfoByCLIndex( unsigned int uLineNum ) const {
	slinfo_container_type::const_iterator c_itSLInfo, c_iendSLInfo;

	c_iendSLInfo = m_containerSLInfo.end();
	for ( c_itSLInfo = m_containerSLInfo.begin(); c_itSLInfo<c_iendSLInfo; ++c_itSLInfo ) {
		if ( uLineNum == (*c_itSLInfo)->m_uLineIndex ) {
			return (*c_itSLInfo);
		}
	}
	
	return NULL;
}

CaretObjBase* StuffObjBase::CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {
	return _CreateCaretObj( uLineNum, xPosHitInCanvas, pEditorRoot );
}

PosObjBase* StuffObjBase::CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {
	return _CreatePosObj( uLineNum, xPosHitInCanvas, pEditorRoot );
}

CaretObjBase* StuffObjBase::_CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {
	return NULL;
}

PosObjBase* StuffObjBase::_CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {
	return NULL;
}

BOOL StuffObjBase::_IsNeedNewCanvasLine( unsigned int uCurPosStart, unsigned int uSpaceOffer, unsigned int uSpaceNeed ) {
	return ( uSpaceNeed > uSpaceOffer ) && ( uCurPosStart != 0 );
}

BOOL StuffObjBase::GetBeginPos( unsigned int& uCLIndex, unsigned int& uXPosInCanvas ) const {
	if ( m_containerSLInfo.size() == 0 ) return FALSE;
	StuffSegmentLocationInfo* pSSLInfo = NULL;

	pSSLInfo = m_containerSLInfo[ 0 ];
	//
	uCLIndex = pSSLInfo->m_uLineIndex;
	uXPosInCanvas = pSSLInfo->m_uPosStart;
	return TRUE;
}

BOOL StuffObjBase::GetEndPos( unsigned int& uCLIndex, unsigned int& uXPosInCanvas ) const {
	if ( m_containerSLInfo.size() == 0 ) return FALSE;
	StuffSegmentLocationInfo* pSSLInfo = NULL;

	pSSLInfo = m_containerSLInfo[ m_containerSLInfo.size() - 1 ];
	//
	uCLIndex = pSSLInfo->m_uLineIndex;
	uXPosInCanvas = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
	return TRUE;
}

BOOL StuffObjBase::CloneForwardHalfPart( const PosObjBase* pPosObj, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObj || !pEditorRoot || !ppStuffObjClone )
		return FALSE;
	PosObjBase* pPosObjBegin = NULL;
	
	pPosObjBegin = new CPosObjBegin();
	CFuncPack fpkDelPosObjBegin( gfnDelAnyObj< PosObjBase >, pPosObjBegin );
	//
	if ( pPosObj->IsLessEqual( pPosObjBegin, pEditorRoot ) )
		return FALSE;
	//
	return CloneInRange( pPosObjBegin, pPosObj, pEditorRoot, ppStuffObjClone );
}

BOOL StuffObjBase::CloneBackwardHalfPart( const PosObjBase* pPosObj, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObj || !pEditorRoot || !ppStuffObjClone )
		return FALSE;
	unsigned int uStuffObjTotalCount;
	PosObjBase* pPosObjEnd = NULL;

	uStuffObjTotalCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
	if ( uStuffObjTotalCount == 0 )
		return FALSE;
	pPosObjEnd = new CPosObjStone( uStuffObjTotalCount - 1, CPosObjStone::ESIDETYPE_RIGHT );
	CFuncPack fpkDelPosObjEnd( gfnDelAnyObj< PosObjBase >, pPosObjEnd );
	//
	if ( pPosObjEnd->IsLessEqual( pPosObj, pEditorRoot ) )
		return FALSE;
	//
	return CloneInRange( pPosObj, pPosObjEnd, pEditorRoot, ppStuffObjClone );
}

void StuffObjBase::_ReleaseSpace() {
	slinfo_container_type::iterator itSLInfo, iendSLInfo;
	StuffSegmentLocationInfo* pSLInfo = NULL;

	iendSLInfo = m_containerSLInfo.end();
	for ( itSLInfo = m_containerSLInfo.begin(); itSLInfo<iendSLInfo; ++itSLInfo ) {	
		pSLInfo = (*itSLInfo);
		_DeleteLocationMetaData( pSLInfo->m_pMetaData );
		delete pSLInfo;
		pSLInfo = NULL;
	}
	m_containerSLInfo.clear();
}

BOOL StuffObjBase::_EatSpace( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat ) {
	void* pMetaData = NULL;
	StuffSegmentLocationInfo* pSLInfo = NULL;

	if ( !_CreateLocationMetaData( uLineNum, uPosStart, uSpaceOffer, uSpaceEat, &pMetaData ) ) 
		return FALSE;
	pSLInfo = new StuffSegmentLocationInfo();
	pSLInfo->m_uLineIndex = uLineNum;
	pSLInfo->m_uPosStart = uPosStart;
	pSLInfo->m_uSpace = uSpaceEat;
	pSLInfo->m_pMetaData = pMetaData;
	m_containerSLInfo.push_back( pSLInfo );

	return TRUE;
}

BOOL StuffObjBase::_IsNeedMoreSpace( unsigned int& uSpaceNeed ) {
	unsigned int uLengthSum;
	unsigned int uLengthFilled = 0;
	slinfo_container_type::iterator itSLInfo, iendSLInfo;
	StuffSegmentLocationInfo* pSLInfo = NULL;
	
	uLengthFilled = 0;
	iendSLInfo = m_containerSLInfo.end();
	for ( itSLInfo = m_containerSLInfo.begin(); itSLInfo<iendSLInfo; ++itSLInfo ) {
		pSLInfo = (*itSLInfo);
		uLengthFilled += pSLInfo->m_uSpace;
	}
	uLengthSum = GetLength();
	uSpaceNeed = uLengthSum - uLengthFilled;
	if ( ( m_containerSLInfo.size() == 0 ) && ( uLengthSum == 0 ) )
		return TRUE; // let the "uLenthSum == 0" StuffObj a change to hold a space, save the space to m_containerSLInfo.
	return uLengthFilled < uLengthSum;
}

BOOL StuffObjBase::_GetRect( HMEditorLayoutEngine* pEditorLayoutEngine, const StuffSegmentLocationInfo* pSLInfo, RECT& rect ) {
	if ( !pEditorLayoutEngine || !pSLInfo ) return FALSE;
	unsigned int uLineTopPos;
	unsigned int uStuffObjTopPos;
	unsigned int uStuffObjHeight;
	CanvasLineInfo* pCLInfo = NULL;

	uStuffObjHeight = GetHeight();
	pCLInfo = pEditorLayoutEngine->_GetCanvasLineInfo( pSLInfo->m_uLineIndex );
	if ( !pCLInfo ) return FALSE;
	if ( !pEditorLayoutEngine->_GetLineTopPosition( pCLInfo, uLineTopPos ) )
		return FALSE;
	if ( uLineTopPos + pCLInfo->m_uHeight < uStuffObjHeight ) {
		assert( FALSE );
		return FALSE;
	}
	uStuffObjTopPos = uLineTopPos + pCLInfo->m_uHeight - uStuffObjHeight;
	::SetRect( &rect, pSLInfo->m_uPosStart, uStuffObjTopPos, pSLInfo->m_uPosStart + pSLInfo->m_uSpace, uStuffObjTopPos + uStuffObjHeight );
	return TRUE;
}

BOOL StuffObjBase::_GetSSLInfoByCLIndex( unsigned int uIndexCLInfo, StuffSegmentLocationInfo** ppSSLInfo ) {
	slinfo_container_type::iterator itSSLInfo, iendSSLInfo;

	iendSSLInfo = m_containerSLInfo.end();
	for ( itSSLInfo = m_containerSLInfo.begin(); itSSLInfo<iendSSLInfo; ++itSSLInfo ) {
		if ( (*itSSLInfo)->m_uLineIndex == uIndexCLInfo ) {
			*ppSSLInfo = *itSSLInfo;
			return TRUE;
		}
	}

	return FALSE;
}

BOOL StuffObjBase::HitTest( unsigned int uLineNum, unsigned int uXPosInCanvas ) const {
	return _HitTest( uLineNum, uXPosInCanvas );
}

BOOL StuffObjBase::_HitTest( unsigned int uLineNum, unsigned int uXPosInCanvas ) const {
	slinfo_container_type::const_iterator c_itSSLInfo, c_iendSSLInfo;
	const StuffSegmentLocationInfo* pSSLInfo = NULL;

	c_iendSSLInfo = m_containerSLInfo.end();
	for ( c_itSSLInfo = m_containerSLInfo.begin(); c_itSSLInfo<c_iendSSLInfo; ++c_itSSLInfo ) {
		pSSLInfo = (*c_itSSLInfo);
		if ( (pSSLInfo->m_uLineIndex == uLineNum) ) {
			return ( ( uXPosInCanvas >= pSSLInfo->m_uPosStart ) 
			&& ( uXPosInCanvas <= ( pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace ) ) );
		}
	}
	return FALSE;
}

BOOL StuffObjBase::_HitTest( unsigned int uCLIndexForward, unsigned int uXPosForward, unsigned int uCLIndexBackward, unsigned int uXPosBackward ) const {
	if ( m_containerSLInfo.size() == 0 ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uCLIndex;
	unsigned int uXPosInCanvas;
	BOOL bStuffBeginAtBackwardLeft = FALSE;
	BOOL bStuffEndAtForwardRight = FALSE;
	
	// check bStuffBeginAtBackwardLeft
	if ( !GetBeginPos( uCLIndex, uXPosInCanvas ) )
		return FALSE;
	if ( uCLIndex < uCLIndexBackward ) {
		bStuffBeginAtBackwardLeft = TRUE;
	} else if ( uCLIndex == uCLIndexBackward ) {
		bStuffBeginAtBackwardLeft = ( uXPosInCanvas < uXPosBackward );
	} else {
		bStuffBeginAtBackwardLeft = FALSE;
	}
	// check bStuffEndAtForwardRight
	if ( !GetEndPos( uCLIndex, uXPosInCanvas ) )
		return FALSE;
	if ( uCLIndex > uCLIndexForward ) {
		bStuffEndAtForwardRight = TRUE;
	} else if ( uCLIndex == uCLIndexForward ) {
		bStuffEndAtForwardRight = ( uXPosInCanvas > uXPosForward );
	} else {
		bStuffEndAtForwardRight = FALSE;
	}
	
	return ( bStuffBeginAtBackwardLeft && bStuffEndAtForwardRight );
}

BOOL StuffObjBase::IsInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot ) const {
	if ( !pPosObjBegin || !pPosObjEnd || !pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	unsigned int uCLIndexForward;
	unsigned int uXPosForward;
	unsigned int uCLIndexBackward;
	unsigned int uXPosBackward;
	Json::Value nodeLineFeed;
	Json::Value nodeData;
	unsigned int uStuffObjHeightForward;
	unsigned int uStuffObjHeightBackward;

	if ( pPosObjBegin->IsLessEqual( pPosObjEnd, pEditorRoot ) ) {
		pPosObjForward = pPosObjBegin;
		pPosObjBackward = pPosObjEnd;
	} else {
		pPosObjForward = pPosObjEnd;
		pPosObjBackward = pPosObjBegin;
	}
	if ( !pPosObjForward->GetPosition( uCLIndexForward, uXPosForward, uStuffObjHeightForward, pEditorRoot ) )
		return FALSE;
	if ( !pPosObjBackward->GetPosition( uCLIndexBackward, uXPosBackward, uStuffObjHeightBackward, pEditorRoot ) )
		return FALSE;
	if ( uCLIndexForward > uCLIndexBackward ) {
		assert( FALSE );
		return FALSE;
	} else if ( uCLIndexForward == uCLIndexBackward ) {
		if ( uXPosForward > uXPosBackward ) {
			assert( FALSE );
			return FALSE;
		} else if ( uXPosForward == uXPosBackward ) {
			return FALSE;
		}
	}
	// check is hit 
	if ( !_HitTest( uCLIndexForward, uXPosForward, uCLIndexBackward, uXPosBackward ) )
		return FALSE;

	return TRUE;
}

void StuffObjBase::SetAttributes( const stuffobjattri_container_type& containerAttri, HMEditorRoot* pEditorRoot ) {
	stuffobjattri_container_type::const_iterator citStuffObj, ciendStuffObj;

	ciendStuffObj = containerAttri.end();
	for ( citStuffObj = containerAttri.begin(); citStuffObj!=ciendStuffObj; ++citStuffObj ) {
		_SetAttribute( *citStuffObj, pEditorRoot );
	}
}