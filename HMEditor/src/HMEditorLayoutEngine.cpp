#include "stdafx.h"
#include "HMEditorRoot.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorData.h"
#include "HMEditorCanvas.h"
#include "HMEditorView.h"
#include "StuffObjBase.h"
#include "HMEditorEventDefs.h"
#include "HMEditorMisc.h"
#include "HMEditorDefs.h"
#include "HMEditorCfgParam.h"
#include "PositionObj.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include <assert.h>
#include <stdio.h>
#include "tchar.h"
//
static BOOL IsNullRect( const RECT& rect );
static void ClipIds( const HMEditorLayoutEngine::stuffobjid_container_type& containerIdSrc, const HMEditorLayoutEngine::stuffobjid_container_type& containerIdNeedClip, HMEditorLayoutEngine::stuffobjid_container_type& containerIdDest );
static BOOL IntersectIds( const HMEditorLayoutEngine::stuffobjid_container_type& containerIdLHV, const HMEditorLayoutEngine::stuffobjid_container_type& containerIdRHV, HMEditorLayoutEngine::stuffobjid_container_type& containerIdDest );
//
CanvasLineInfo::CanvasLineInfo() 
: m_uHeight( 0 )
, m_uEndPosition( 0 ) {
}
CanvasLineInfo::~CanvasLineInfo() {
}

HMEditorLayoutEngine::HMEditorLayoutEngine( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot )
, m_uStuffObjTotalHeight( 0 )
, m_uZoomScaleCur( ZOOMSCALE_RAW ) {
	_Reset();
	_Init();
}

HMEditorLayoutEngine::~HMEditorLayoutEngine() {
	_Clear();
}

void HMEditorLayoutEngine::_Init() {
}

BOOL HMEditorLayoutEngine::_CalcStuffObjTotalHeight( unsigned int& uTotalHeight ) const {
	if ( m_containerCanvasLineInfo.size() == 0 ) {
		uTotalHeight = 0;
		return TRUE;
	}
	CanvasLineInfo* pCanvasLineInfo = NULL;
	unsigned int uLineTopPos;

	pCanvasLineInfo = m_containerCanvasLineInfo[ m_containerCanvasLineInfo.size() - 1 ];
	if ( !pCanvasLineInfo ) 
		return FALSE;
	if ( !_GetLineTopPosition( pCanvasLineInfo, uLineTopPos ) )
		return FALSE;
	//
	uTotalHeight = uLineTopPos + pCanvasLineInfo->m_uHeight;
	// save it to cache.
	m_uStuffObjTotalHeight = uTotalHeight;
	return TRUE;
}

BOOL HMEditorLayoutEngine::_CalcCanvasHeight( unsigned int& uCanvasHeight ) const {
	unsigned int uStuffObjTotalHeight;
	RECT rcViewInWnd;

	if ( !_CalcStuffObjTotalHeight( uStuffObjTotalHeight ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	// check if longer than the height of HMEditorView.
	m_pEditorRoot->m_pEditorView->GetCanvas()->m_pEditorView->GetRect( rcViewInWnd );
	uCanvasHeight = max( uStuffObjTotalHeight, m_pEditorRoot->m_pEditorView->GetCanvas()->m_ptViewLTOriginInCanvas.y + abs( rcViewInWnd.bottom - rcViewInWnd.top ) );
	
	return TRUE;
}

BOOL HMEditorLayoutEngine::ReCalcStuffObjPosition( unsigned int uStuffObjId ) {
	if ( !m_pEditorRoot ) return FALSE;
	StuffObjBase* pStuffObj = NULL;
	HMEditorData::stuffobj_container_type containerStuffObj;
	unsigned int uCanvasWidth;
	unsigned int uCanvasHeight;

	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjId, &pStuffObj ) )
		return FALSE;
	if ( !pStuffObj ) return FALSE;
	if ( !m_pEditorRoot->m_pEditorData->GetAllBackwardStuffObj( pStuffObj->GetId(), containerStuffObj ) )
		return FALSE;
	containerStuffObj.push_front( pStuffObj );
	//
	if ( !_ClearBackwardStuffObjPosInfo( pStuffObj->GetId() ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	//
	if ( m_containerCanvasLineInfo.size() == 0 ) {
		_PushBackNewLine();
	}

	//
	_FlushUselessBackground();

	//
	_CalcStuffObjPosition( containerStuffObj );

	// update "m_sizeCanvas" & "memory bitmap" in HMEditorCanvas.
	if ( !_GetCanvasWidth( uCanvasWidth ) )
		return FALSE;
	if ( !_CalcCanvasHeight( uCanvasHeight ) ) 
		return FALSE;
	SIZE newCanvasSize;

	newCanvasSize.cx = uCanvasWidth;
	newCanvasSize.cy = uCanvasHeight;
	m_pEditorRoot->m_pEditorView->GetCanvas()->_SetCanvasSize( newCanvasSize );
	return TRUE;
}

BOOL HMEditorLayoutEngine::CalcNewStuffObjPosition( StuffObjBase* pStuffObj ) {
	if ( !pStuffObj )
		return FALSE;
	unsigned int uCanvasWidth;
	unsigned int uCanvasHeight;
	//
	if ( !_GetCanvasWidth( uCanvasWidth ) )
		return FALSE;
	
	if ( !_CalcNewStuffObjPosition( pStuffObj, uCanvasWidth ) )
		return FALSE;

	// update "m_sizeCanvas" & "memory bitmap" in HMEditorCanvas.
	if ( !_CalcCanvasHeight( uCanvasHeight ) )
		return FALSE;	
	SIZE newCanvasSize;

	newCanvasSize.cx = uCanvasWidth;
	newCanvasSize.cy = uCanvasHeight;
	m_pEditorRoot->m_pEditorView->GetCanvas()->_SetCanvasSize( newCanvasSize );

	return TRUE;
}

BOOL HMEditorLayoutEngine::_CalcNewStuffObjPosition( StuffObjBase* pStuffObj, unsigned int uCanvasWidth ) {
	if ( !pStuffObj || ( uCanvasWidth == 0 ) )
		return FALSE;
	CanvasLineInfo* pCanvasLineInfo = NULL;	
	unsigned int uLineTopPos;
	unsigned int uLineIndex;
	unsigned int uPosStart;
	unsigned int uSpaceOffer;
	unsigned int uSpaceEat;
	unsigned int uSpaceNeed;
	
	//
	pCanvasLineInfo = _GetEndLineInfo();
	if ( !pCanvasLineInfo ) 
		return FALSE;
	//
	if ( !_GetLineTopPosition( pCanvasLineInfo, uLineTopPos ) )
		return FALSE;
	if ( !_LineInfo2LineIndex( pCanvasLineInfo, uLineIndex ) )
		return FALSE;
	// layout stuff object.
	pStuffObj->_ReleaseSpace();
	pStuffObj->_SetZoomScale( m_uZoomScaleCur, m_pEditorRoot );
	while ( pStuffObj->_IsNeedMoreSpace( uSpaceNeed ) ) {
		uPosStart = pCanvasLineInfo->m_uEndPosition;
		uSpaceOffer = ( uCanvasWidth <= uPosStart ) ? 0 : (uCanvasWidth - uPosStart); 
		//if ( ( uSpaceNeed > uSpaceOffer ) && ( uPosStart != 0 ) ) {
		if ( pStuffObj->_IsNeedNewCanvasLine( uPosStart, uSpaceOffer, uSpaceNeed ) ) {
			pCanvasLineInfo = _PushBackNewLine();
			uPosStart = pCanvasLineInfo->m_uEndPosition;
			uSpaceOffer = uCanvasWidth - uPosStart;
			++uLineIndex;
		}
		// stuff object eat space.
		if ( !pStuffObj->_EatSpace( uLineIndex, uPosStart, uSpaceOffer, uSpaceEat ) ) 
			return FALSE;
		//assert( uSpaceEat <= uSpaceOffer );  
		//if ( uSpaceEat > uSpaceOffer )
		//	return FALSE;
		//
		pCanvasLineInfo->m_uEndPosition += uSpaceEat;
		pCanvasLineInfo->m_uHeight = max ( pStuffObj->GetHeight(), pCanvasLineInfo->m_uHeight );
		pCanvasLineInfo->m_containerStuffObjId.push_back( pStuffObj->GetId() );
	}

	if ( pCanvasLineInfo->m_containerStuffObjId.size() == 1 ) {
		pCanvasLineInfo->m_uHeight = pStuffObj->GetHeight();
	}

	return TRUE;
}

BOOL HMEditorLayoutEngine::_GetCanvasWidth( unsigned int& uCanvasWidth ) {
	if ( !m_pEditorRoot->m_pEditorView->GetCanvas() ) return FALSE;
	SIZE sizeCanvas;
	
	sizeCanvas = m_pEditorRoot->m_pEditorView->GetCanvas()->GetSize();
	uCanvasWidth = sizeCanvas.cx;
	return TRUE;
}

void HMEditorLayoutEngine::GetAllStuffObjIdInLayoutEngine( stuffobjid_container_type& containerStuffObjId ) {
	_GetAllStuffObjIdInLayoutEngine( containerStuffObjId );
}

unsigned int HMEditorLayoutEngine::GetStuffObjCountInLayoutEngine() {
	unsigned int uStuffObjIdLast;
	canvaslineinfo_container_type::iterator itCLInfo, iendCLInfo;
	CanvasLineInfo* pCLInfo = NULL;
	stuffobjid_container_type::iterator itStuffObjId, iendStuffObjId;
	unsigned int uStuffObjCount = 0;

	uStuffObjCount = 0;
	iendCLInfo = m_containerCanvasLineInfo.end();
	for ( itCLInfo = m_containerCanvasLineInfo.begin(); itCLInfo!=iendCLInfo; ++itCLInfo ) {
		pCLInfo = *itCLInfo;

		if ( uStuffObjCount == 0 ) {
			uStuffObjCount = pCLInfo->m_containerStuffObjId.size();
			if ( uStuffObjCount != 0 )
				uStuffObjIdLast = pCLInfo->m_containerStuffObjId[ uStuffObjCount - 1 ];
		} else {
			iendStuffObjId = pCLInfo->m_containerStuffObjId.end();
			for ( itStuffObjId = pCLInfo->m_containerStuffObjId.begin(); itStuffObjId!=iendStuffObjId; ++itStuffObjId ) {
				if ( uStuffObjIdLast != *itStuffObjId ) //skip the last one same id. 
				{
					++uStuffObjCount;
					uStuffObjIdLast = *itStuffObjId;
				}
			}
		}
	}

	return uStuffObjCount;
}

BOOL HMEditorLayoutEngine::_GetBackwardStuffObjIds( unsigned int idStuffObjIdStart, stuffobjid_container_type& containerStuffObjId ) const {
	unsigned int uCLCount;
	unsigned int uCLIndex;
	CanvasLineInfo* pCLInfo = NULL;
	BOOL bFind = FALSE;
	stuffobjid_container_type::const_iterator citId, ciendId;
	unsigned int uStuffObjIdLast;
	
	containerStuffObjId.clear();
	uCLCount = m_containerCanvasLineInfo.size();
	for ( uCLIndex = 0; uCLIndex<uCLCount; ++uCLIndex ) {
		pCLInfo = m_containerCanvasLineInfo[ uCLIndex ];
		if ( bFind ) {
			ciendId = pCLInfo->m_containerStuffObjId.end();
			for ( citId = pCLInfo->m_containerStuffObjId.begin(); citId!=ciendId; ++citId ) {
				if ( *citId != uStuffObjIdLast ) {
					uStuffObjIdLast = *citId;
					containerStuffObjId.push_back( *citId );
				}
				continue;
			}
		} else {
			ciendId = pCLInfo->m_containerStuffObjId.end();
			for ( citId = pCLInfo->m_containerStuffObjId.begin(); citId!=ciendId; ++citId ) {
				if ( !bFind ) {
					if ( *citId != idStuffObjIdStart ) 
						continue;
					bFind = TRUE;
					assert( containerStuffObjId.size() == 0 );
					uStuffObjIdLast = *citId;
					containerStuffObjId.push_back( *citId );
				} else {
					if ( *citId != uStuffObjIdLast ) {
						uStuffObjIdLast = *citId;
						containerStuffObjId.push_back( *citId );
					}
				}
			}
		}
	}

	return bFind;
}

void HMEditorLayoutEngine::_GetAllStuffObjIdInLayoutEngine( stuffobjid_container_type& containerStuffObjId ) {
	unsigned int uStuffObjIdLast;
	canvaslineinfo_container_type::iterator itCLInfo, iendCLInfo;
	CanvasLineInfo* pCLInfo = NULL;
	stuffobjid_container_type::iterator itStuffObjId, iendStuffObjId;

	containerStuffObjId.clear();
	iendCLInfo = m_containerCanvasLineInfo.end();
	for ( itCLInfo = m_containerCanvasLineInfo.begin(); itCLInfo!=iendCLInfo; ++itCLInfo ) {
		pCLInfo = *itCLInfo;
		
		if ( containerStuffObjId.size() == 0 ) {
			containerStuffObjId = pCLInfo->m_containerStuffObjId;
		} else {
			iendStuffObjId = pCLInfo->m_containerStuffObjId.end();
			for ( itStuffObjId = pCLInfo->m_containerStuffObjId.begin(); itStuffObjId!=iendStuffObjId; ++itStuffObjId ) {
				if ( uStuffObjIdLast != *itStuffObjId ) //skip the last one same id.
					containerStuffObjId.push_back( *itStuffObjId );
			}
		}

		// record last uStuffObjIdLast
		if ( containerStuffObjId.size() != 0 ) {
			uStuffObjIdLast = containerStuffObjId[ containerStuffObjId.size() - 1 ];
		}
	}

	// maybe need more code here to check if every stuff object id is unique.
}

BOOL HMEditorLayoutEngine::IsStuffObjHere( unsigned int uStuffObjId ) {
	return _IsStuffObjHere( uStuffObjId );
}

BOOL HMEditorLayoutEngine::_IsStuffObjHere( unsigned int uStuffObjId ) {
	canvaslineinfo_container_type::iterator itCLInfo, iendCLInfo;
	CanvasLineInfo* pCLInfo = NULL;
	stuffobjid_container_type::iterator itStuffObjId, iendStuffObjId;

	iendCLInfo = m_containerCanvasLineInfo.end();
	for ( itCLInfo = m_containerCanvasLineInfo.begin(); itCLInfo!=iendCLInfo; ++itCLInfo ) {
		pCLInfo = *itCLInfo;

		iendStuffObjId = pCLInfo->m_containerStuffObjId.end();
		for ( itStuffObjId = pCLInfo->m_containerStuffObjId.begin(); itStuffObjId!=iendStuffObjId; ++itStuffObjId ) {
			if ( uStuffObjId == *itStuffObjId ) { //skip the last one same id.
				return TRUE;
			}
		}
	}

	return FALSE;
}

BOOL HMEditorLayoutEngine::CalcAllStuffObjTotalHeight( unsigned int uCanvasWidthDest, unsigned int& uStuffObjTotalHeightCalc ) {
	unsigned int uCanvasWidthCur = 0;
	unsigned int uStuffObjTotalHeightCur = 0;
	unsigned int uStuffObjTotalHeightResume = 0;
	HMEditorData::stuffobj_container_type containerStuffObj;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	stuffobjid_container_type containerStuffObjId;
	StuffObjBase* pStuffObj = NULL;
	BOOL bCalcSuccess = FALSE;

	if ( !_GetCanvasWidth( uCanvasWidthCur ) )
		return FALSE;
	if ( !_CalcStuffObjTotalHeight( uStuffObjTotalHeightCur ) )
		return FALSE;
	if ( uCanvasWidthCur == uCanvasWidthDest ) {
		uStuffObjTotalHeightCalc = uStuffObjTotalHeightCur;
		return TRUE;
	}
	// test uCanvasWidthDest, and calc uCanvasHeightCalc.
	containerStuffObj.clear();
	_GetAllStuffObjIdInLayoutEngine( containerStuffObjId );
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( containerStuffObjId, containerStuffObj ) ) {
		assert( FALSE );
		return FALSE;
	}

	_Reset( FALSE );
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = (*itStuffObj);
		_CalcNewStuffObjPosition( pStuffObj, uCanvasWidthDest );
	}

	// get uCanvasHeightCalc
	bCalcSuccess = _CalcStuffObjTotalHeight( uStuffObjTotalHeightCalc );
	if ( !bCalcSuccess ) {
		assert( FALSE );
	} 
	
	// resume to old width.
	_Reset( FALSE );
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = (*itStuffObj);
		_CalcNewStuffObjPosition( pStuffObj, uCanvasWidthCur );
	}
	
	return bCalcSuccess;
}

BOOL HMEditorLayoutEngine::CalcAllStuffObjPosition( unsigned int uNewCanvasWidth ) {
	if ( uNewCanvasWidth == 0 )
		return FALSE;
	HMEditorData::stuffobj_container_type containerStuffObj;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj = NULL;
//	unsigned int uCanvasWidth;
	unsigned int uCanvasHeight;
	stuffobjid_container_type containerStuffObjId;
	
	//if ( !_GetCanvasWidth( uCanvasWidth ) )
	//	return FALSE;
	//if ( uCanvasWidth == uNewCanvasWidth )
	//	return TRUE;
	//
	containerStuffObj.clear();
	//m_pEditorData->_GetAllStuffObj( containerStuffObj );
	_GetAllStuffObjIdInLayoutEngine( containerStuffObjId );
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( containerStuffObjId, containerStuffObj ) ) {
		assert( FALSE );
		return FALSE;
	}
	//
	_Reset();
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = (*itStuffObj);
		_CalcNewStuffObjPosition( pStuffObj, uNewCanvasWidth );
	}
	
	// update "m_sizeCanvas" & "memory bitmap" in HMEditorCanvas.
	if ( !_CalcCanvasHeight( uCanvasHeight ) )
		return FALSE;
	SIZE newCanvasSize;

	newCanvasSize.cx = uNewCanvasWidth;
	newCanvasSize.cy = uCanvasHeight;
	m_pEditorRoot->m_pEditorView->GetCanvas()->_SetCanvasSize( newCanvasSize );
	
	//
	Notify( HMEDITORLAYOUTENGINE_EVENT_CALCALLSTUFFOBJPOSITION );

	return TRUE;
}
/////////////////////////////////////////////////////////////////////
// 
//       ----------------------------------------------------
//       |XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX|
//       |XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX|
//       |XXXXXXXXXXXXXXXXXX|        --- rcPart1 ---        |
//       |--------------------------------------------------|
//       |                                                  |
//       |                                                  |                                                  
//       |                                                  |
//       |               --- rcPart2 ---                    |
//       |                                                  |
//       |                                                  |
//       |                                                  |
//       |                                                  |
//		 ----------------------------------------------------
//
void HMEditorLayoutEngine::_FlushUselessBackground() {
	canvaslineinfo_container_type::iterator itCLInfo;
	unsigned int uCanvasWidth;
	unsigned int uMemBitmapHeight;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uLineTopPos;
	RECT rcPart1;
	RECT rcPart2;

	if ( !_GetCanvasWidth( uCanvasWidth ) )
		return;
	uMemBitmapHeight = m_pEditorRoot->m_pEditorView->GetCanvas()->m_sizeMemBitmap.cy;
	
	pCLInfo = _GetEndLineInfo();
	if ( !pCLInfo )
		return;
	if ( !_GetLineTopPosition( pCLInfo, uLineTopPos ) )
		return;
	//
	rcPart1.left = pCLInfo->m_uEndPosition;
	rcPart1.top = uLineTopPos;
	rcPart1.right = uCanvasWidth;
	rcPart1.bottom = rcPart1.top + pCLInfo->m_uHeight;
	//
	rcPart2.left = 0;
	rcPart2.right = uCanvasWidth;
	rcPart2.top = uLineTopPos + pCLInfo->m_uHeight;
	rcPart2.bottom = uMemBitmapHeight;
	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->_EraseCanvasBK( rcPart1 );
	m_pEditorRoot->m_pEditorView->GetCanvas()->_AddDirtyArea( rcPart1 );
	m_pEditorRoot->m_pEditorView->GetCanvas()->_EraseCanvasBK( rcPart2 );
	m_pEditorRoot->m_pEditorView->GetCanvas()->_AddDirtyArea( rcPart2 );

}

void HMEditorLayoutEngine::_CalcStuffObjPosition( stuffobj_container_type& containerStuffObj ) {
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj = NULL;
	unsigned int uCanvasWidth;
	
	if ( !_GetCanvasWidth( uCanvasWidth ) )
		return;
	//
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = (*itStuffObj);
		_CalcNewStuffObjPosition( pStuffObj, uCanvasWidth );
	}
}

unsigned int HMEditorLayoutEngine::GetCanvasLineCount() const {
	return m_containerCanvasLineInfo.size();
}

CanvasLineInfo* HMEditorLayoutEngine::GetCanvasLineInfo( unsigned int uIndexCLI ) {
	return _GetCanvasLineInfo( uIndexCLI );
}

CanvasLineInfo* HMEditorLayoutEngine::_GetCanvasLineInfo( unsigned int uIndexCLI ) {
	if ( uIndexCLI >= m_containerCanvasLineInfo.size() )
		return NULL;
	return m_containerCanvasLineInfo[ uIndexCLI ];
}

BOOL HMEditorLayoutEngine::_GetLineTopPosition( unsigned int uIndexLine, unsigned int& uLineTopPos ) const {
	if ( uIndexLine >= m_containerCanvasLineInfo.size() ) 
		return FALSE;
	CanvasLineInfo* pCLInfo = NULL;
	
	pCLInfo = m_containerCanvasLineInfo[ uIndexLine ];
	uLineTopPos = pCLInfo->m_uCLTopPos;
	return TRUE;
}

//BOOL HMEditorLayoutEngine::_GetLineTopPosition( unsigned int uIndexLine, unsigned int& uLineTopPos ) const {
//	if ( uIndexLine >= m_containerCanvasLineInfo.size() ) 
//		return FALSE;
//	unsigned int uHeightSum = 0;
//	canvaslineinfo_container_type::const_iterator c_itInfo, c_iendInfo;
//	
//	uHeightSum = 0;
//	c_iendInfo = m_containerCanvasLineInfo.end();
//	for ( c_itInfo = m_containerCanvasLineInfo.begin(); c_itInfo<c_iendInfo; ++c_itInfo ) {
//		if ( uIndexLine == 0 ) {
//			uLineTopPos = uHeightSum;
//			return TRUE;
//		} 
//		--uIndexLine;
//		uHeightSum += (*c_itInfo)->m_uHeight;
//	}
//
//	return FALSE;
//}

BOOL HMEditorLayoutEngine::GetLineTopPositon( unsigned int uIndexLine, unsigned int& uLineTopPos ) const {
	return _GetLineTopPosition( uIndexLine, uLineTopPos );
}

BOOL HMEditorLayoutEngine::_GetLineTopPosition( const CanvasLineInfo* pLineInfo, unsigned int& uLineTopPos ) const {
	if ( !pLineInfo ) 
		return FALSE;
	uLineTopPos = pLineInfo->m_uCLTopPos;
	return TRUE;
}
//BOOL HMEditorLayoutEngine::_GetLineTopPosition( const CanvasLineInfo* pLineInfo, unsigned int& uLineTopPos ) const {
//	if ( !pLineInfo ) 
//		return FALSE;
//	unsigned int uHeightSum = 0;
//	canvaslineinfo_container_type::const_iterator c_itInfo, c_iendInfo;
//
//	uHeightSum = 0;
//	c_iendInfo = m_containerCanvasLineInfo.end();
//	for ( c_itInfo = m_containerCanvasLineInfo.begin(); c_itInfo<c_iendInfo; ++c_itInfo ) {
//		if ( pLineInfo == (*c_itInfo) ) {
//			uLineTopPos = uHeightSum;
//			return TRUE;
//		} 
//		uHeightSum += (*c_itInfo)->m_uHeight;
//	}
//
//	return FALSE;
//}

BOOL HMEditorLayoutEngine::HitTest( unsigned int uYPosInCanvas, const CanvasLineInfo** ppCLInfo, unsigned int* puIndexCanvasLine ) const {
	return _HitTest( uYPosInCanvas, ppCLInfo, puIndexCanvasLine );
}

BOOL HMEditorLayoutEngine::_HitTest( unsigned int uYPosInCanvas, const CanvasLineInfo** ppCLInfo, unsigned int* puIndexCanvasLine ) const {
	canvaslineinfo_container_type::const_iterator c_itCLInfo, c_iendCLInfo;
	unsigned int uLineTopPos = 0;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uIndexCL = 0;
	
	uIndexCL = 0;
	uLineTopPos = 0;
	c_iendCLInfo = m_containerCanvasLineInfo.end();
	for ( c_itCLInfo = m_containerCanvasLineInfo.begin(); c_itCLInfo<c_iendCLInfo; ++c_itCLInfo ) {
		pCLInfo = (*c_itCLInfo);
		if ( ( uYPosInCanvas >= uLineTopPos ) && ( uYPosInCanvas <= uLineTopPos + pCLInfo->m_uHeight ) ) {
			*ppCLInfo = pCLInfo;
			if ( puIndexCanvasLine )
				*puIndexCanvasLine = uIndexCL;
			return TRUE;
		}
		uLineTopPos += pCLInfo->m_uHeight;
		++uIndexCL;
	}
	
	return FALSE;
}
BOOL HMEditorLayoutEngine::HitTest( unsigned int uIndexCL, unsigned int uXPosInCanvas, StuffObjBase** ppStuffObj ) {
	return _HitTest( uIndexCL, uXPosInCanvas, ppStuffObj );
}

BOOL HMEditorLayoutEngine::_HitTest( unsigned int uIndexCL, unsigned int uXPosInCanvas, StuffObjBase** ppStuffObj ) {
	CanvasLineInfo* pCLInfo = NULL;
	HMEditorData::stuffobj_container_type containerStuffObj;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObjTmp = NULL;

	pCLInfo = _GetCanvasLineInfo( uIndexCL );
	assert( pCLInfo );
	if ( !pCLInfo )
		return FALSE;
	// get containerStuffObj
	if ( !m_pEditorRoot->m_pEditorData->_GetStuffObjById( pCLInfo->m_containerStuffObjId, containerStuffObj ) ) {
		assert( FALSE );
		return FALSE;
	}
	// get ppStuffObj.
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObjTmp = (*itStuffObj);
		if ( pStuffObjTmp->HitTest( uIndexCL, uXPosInCanvas ) ) {
			if ( ppStuffObj )
				*ppStuffObj = pStuffObjTmp;
			return TRUE;
		}
	}

	return FALSE;
}

BOOL HMEditorLayoutEngine::_LineInfo2LineIndex( const CanvasLineInfo* pLineInfo, unsigned int& uLineIndex ) const {
	canvaslineinfo_container_type::const_iterator c_itLineInfo, c_iendLineInfo;
	unsigned int uIndex;

	uIndex = 0;
	c_iendLineInfo = m_containerCanvasLineInfo.end();
	for ( c_itLineInfo = m_containerCanvasLineInfo.begin(); c_itLineInfo<c_iendLineInfo; ++c_itLineInfo ) {
		if ( (*c_itLineInfo) == pLineInfo ) {
			uLineIndex = uIndex;
			return TRUE;
		}
		++uIndex;
	}

	return FALSE;
}

void HMEditorLayoutEngine::_Reset( BOOL bEraseBk ) {
	// 
	RECT rcViewInCanvas;
	if ( m_pEditorRoot->m_pEditorView->GetCanvas()->_GetRectViewInCanvas( rcViewInCanvas ) ) {
		if ( !IsNullRect( rcViewInCanvas ) )
			m_pEditorRoot->m_pEditorView->GetCanvas()->_AddDirtyArea( rcViewInCanvas );
		if ( bEraseBk ) {
			m_pEditorRoot->m_pEditorView->GetCanvas()->_EraseCanvasBK();
		}
	}
	//
	_Clear();
	//
	_PushBackNewLine();
}

void HMEditorLayoutEngine::_Clear() {
	canvaslineinfo_container_type::iterator itInfo, iendInfo;
	CanvasLineInfo* pCanvasLineInfo = NULL;

	//
	iendInfo = m_containerCanvasLineInfo.end();
	for ( itInfo = m_containerCanvasLineInfo.begin(); itInfo!=iendInfo; ++itInfo ) {
		pCanvasLineInfo = (*itInfo);
		delete pCanvasLineInfo;
		pCanvasLineInfo = NULL;
	}
	m_containerCanvasLineInfo.clear();
}

CanvasLineInfo* HMEditorLayoutEngine::GetEndLineInfo() {
	return _GetEndLineInfo();
}

CanvasLineInfo* HMEditorLayoutEngine::_GetEndLineInfo() {
	if ( m_containerCanvasLineInfo.size() == 0 ) return NULL;
	//return *( m_containerCanvasLineInfo.begin() + ( m_containerCanvasLineInfo.size() - 1 ) );
	return *( m_containerCanvasLineInfo.rbegin() );
}

CanvasLineInfo* HMEditorLayoutEngine::_PushBackNewLine() {
	CanvasLineInfo* pCanvasLineInfoLast = NULL;
	CanvasLineInfo* pCanvasLineInfoNew = NULL;
	unsigned int uCLTopPos;

	// check last line height.
	if ( m_containerCanvasLineInfo.size() != 0 ) {
		pCanvasLineInfoLast = m_containerCanvasLineInfo[ m_containerCanvasLineInfo.size() - 1 ];
		pCanvasLineInfoLast->m_uHeight = ( pCanvasLineInfoLast->m_uHeight ) ? ( pCanvasLineInfoLast->m_uHeight ) : GetCanvasFontCellHeight( m_pEditorRoot->m_pEditorView->GetCanvas(), m_pEditorRoot->m_pEditorCfgParam->GetZoomScale() );
	}

	// calculate uCLTopPos
	if ( m_containerCanvasLineInfo.size() == 0 )
		uCLTopPos = 0;
	else {
		pCanvasLineInfoLast = m_containerCanvasLineInfo[ m_containerCanvasLineInfo.size() - 1 ];
		uCLTopPos = pCanvasLineInfoLast->m_uCLTopPos + pCanvasLineInfoLast->m_uHeight;
	}

	// 
	pCanvasLineInfoNew = new CanvasLineInfo();
	pCanvasLineInfoNew->m_uHeight = 0;
	pCanvasLineInfoNew->m_uEndPosition = 0;
	pCanvasLineInfoNew->m_uCLTopPos = uCLTopPos;
	m_containerCanvasLineInfo.push_back( pCanvasLineInfoNew );

	return pCanvasLineInfoNew;
}

void HMEditorLayoutEngine::Update( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent ) {
	case HMEDITORVIEW_EVENT_MOVE:
		{
			_OnHMEDITORVIEW_EVENT_MOVE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJ:
		{
			_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJ( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJS:
		{
#ifdef _DEBUG
			DWORD dwTickBegin;
			DWORD dwTickEnd;
			TCHAR szMsg[200];

			dwTickBegin = ::GetTickCount();
#endif //_DEBUG

			_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );

#ifdef _DEBUG
			dwTickEnd = ::GetTickCount();
			_stprintf_s( szMsg, _T("HMEDITORDATA_EVENT_INSERT_STUFFOBJS in HMEditorLayoutEngine time:%dms\n"), dwTickEnd - dwTickBegin );
			::OutputDebugString( szMsg );

#endif //_DEBUG
		}
		break;
	case HMEDITORDATA_EVENT_ERASING_STUFFOBJ:
		{
			_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJ( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_ERASING_STUFFOBJS:
		{
			_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_ZOOMSCALE_CHANGE:
		{
			_OnHMEDITORDATA_EVENT_ZOOMSCALE_CHANGE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void HMEditorLayoutEngine::_OnHMEDITORVIEW_EVENT_MOVE( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	RECT* prcViewInWndNew = NULL;
	RECT* prcViewInWndOld = NULL;
	int nWidthViewNew;
	int nWidthViewOld;

	prcViewInWndNew = (RECT*)pEventParam;
	prcViewInWndOld = (RECT*)pEventParam2;
	nWidthViewNew = prcViewInWndNew->right - prcViewInWndNew->left;
	nWidthViewOld = prcViewInWndOld->right - prcViewInWndOld->left;

	if ( nWidthViewNew != nWidthViewOld ) {
		unsigned int uWidthCanvasNew;
		
		if ( nWidthViewNew < 0 )
			return;
		uWidthCanvasNew = (unsigned int)nWidthViewNew;
		CalcAllStuffObjPosition( uWidthCanvasNew );
	} else {
		unsigned int uCanvasHeight;

		// update "m_sizeCanvas" & "memory bitmap" in HMEditorCanvas.
		if ( !_CalcCanvasHeight( uCanvasHeight ) )
			return ;
		SIZE newCanvasSize;

		newCanvasSize.cx = m_pEditorRoot->m_pEditorView->GetCanvas()->GetSize().cx;
		newCanvasSize.cy = uCanvasHeight;
		m_pEditorRoot->m_pEditorView->GetCanvas()->_SetCanvasSize( newCanvasSize );
	}
}

void HMEditorLayoutEngine::_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_INSERT_STUFFOBJS ) {
		assert( FALSE );
		return;
	}
	stuffobj_container_type* pContainerStuffObj = NULL;
	unsigned int uIndexInsert;
	StuffObjBase* pStuffObj1stInsert = NULL;
	stuffobj_container_type containerStuffObjNeedCalc;
	unsigned int uCanvasWidth;
	unsigned int uCanvasHeight;
	SIZE newCanvasSize;

	pContainerStuffObj = ( stuffobj_container_type* )pEventParam;
	uIndexInsert = pEventParam2;
	//
	if ( pContainerStuffObj->size() == 0 )
		return;
	pStuffObj1stInsert = m_pEditorRoot->m_pEditorData->GetStuffObj( uIndexInsert );
	if ( !pStuffObj1stInsert || ( pStuffObj1stInsert->GetId() != (*pContainerStuffObj)[0]->GetId() ) ) {
		assert( FALSE );
		return;
	}
	//
	m_pEditorRoot->m_pEditorData->_GetAllBackwardStuffObj( pStuffObj1stInsert->GetId(), containerStuffObjNeedCalc );
	containerStuffObjNeedCalc.push_front( pStuffObj1stInsert );
	// clear backward position information.
	_ClearBackwardStuffObjPosInfoByIndex( uIndexInsert );
	//
	if ( m_containerCanvasLineInfo.size() == 0 ) {
		_PushBackNewLine();
	}
	//
	_FlushUselessBackground();
	// calc backward stuff objects position information.
	_CalcStuffObjPosition( containerStuffObjNeedCalc );
	// update "m_sizeCanvas" & "memory bitmap" in HMEditorCanvas.
	if ( !_GetCanvasWidth( uCanvasWidth ) )
		return;
	if ( !_CalcCanvasHeight( uCanvasHeight ) ) 
		return;
	newCanvasSize.cx = uCanvasWidth;
	newCanvasSize.cy = uCanvasHeight;
	m_pEditorRoot->m_pEditorView->GetCanvas()->_SetCanvasSize( newCanvasSize );
	
}

void HMEditorLayoutEngine::_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJ( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	StuffObjBase* pStuffObj = NULL;
	StuffObjBase* pStuffObjNext = NULL;
	unsigned int uStuffObjIndex;
	HMEditorData::stuffobj_container_type containerStuffObj;
	unsigned int uCanvasWidth;
	unsigned int uCanvasHeight;

	pStuffObj = (StuffObjBase*)pEventParam;
	uStuffObjIndex = pEventParam2;
	//

	//// save all stuff object's Id which need to be calculate position.
	m_pEditorRoot->m_pEditorData->_GetAllBackwardStuffObj( pStuffObj->GetId(), containerStuffObj );
	containerStuffObj.push_front( pStuffObj );
	//
	pStuffObjNext = m_pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndex + 1 );
	if ( pStuffObjNext ) {
		_ClearBackwardStuffObjPosInfo( pStuffObjNext->GetId() );
	} else {
		// pStuffObj is a last one, no need to clear m_containerCanvasLineInfo position info.
	}
	
	//
	if ( m_containerCanvasLineInfo.size() == 0 ) {
		_PushBackNewLine();
	}
	
	//
	_FlushUselessBackground();

	//
	_CalcStuffObjPosition( containerStuffObj );

	// update "m_sizeCanvas" & "memory bitmap" in HMEditorCanvas.
	if ( !_GetCanvasWidth( uCanvasWidth ) )
		return;
	if ( !_CalcCanvasHeight( uCanvasHeight ) ) 
		return;
	SIZE newCanvasSize;

	newCanvasSize.cx = uCanvasWidth;
	newCanvasSize.cy = uCanvasHeight;
	m_pEditorRoot->m_pEditorView->GetCanvas()->_SetCanvasSize( newCanvasSize );
}

BOOL IsNullRect( const RECT& rect ) {
	return ( rect.left == rect.right ) && ( rect.top == rect.bottom );
}

BOOL HMEditorLayoutEngine::_MatchStuffObjId( const stuffobjid_container_type& containerStuffObjId, unsigned int& uCLIndex1st, unsigned int& uStuffObjId1st ) const {
	unsigned int uCLCount;
	unsigned int uCLIndex;
	CanvasLineInfo* pCLInfo = NULL;
	stuffobjid_container_type containerIdDest;
	
	uCLCount = m_containerCanvasLineInfo.size();
	for ( uCLIndex = 0; uCLIndex<uCLCount; ++uCLIndex ) {
		pCLInfo = m_containerCanvasLineInfo[ uCLIndex ];
		if ( IntersectIds( pCLInfo->m_containerStuffObjId, containerStuffObjId, containerIdDest ) ) {
			if ( containerIdDest.size() == 0 ) {
				assert( FALSE );
				return FALSE;
			} 
			//
			uStuffObjId1st = containerIdDest[ 0 ];
			uCLIndex1st = uCLIndex;
			return TRUE;
		}
	}
	
	return FALSE;
}

BOOL HMEditorLayoutEngine::_EraseStuffObjPosition( const stuffobjid_container_type& containerStuffObjIdNeedErase ) {
	unsigned int uCLIndex1st;
	unsigned int uStuffObj1st;
	CanvasLineInfo* pCLInfo = NULL;
	stuffobjid_container_type containerIdBackward;
	stuffobjid_container_type containerIdNeedCalc;
	unsigned int uCanvasWidth;
	unsigned int uCanvasHeight;
	stuffobj_container_type containerStuffObjNeedCalc;

	// get uCLIndex1st.
	if ( !_MatchStuffObjId( containerStuffObjIdNeedErase, uCLIndex1st, uStuffObj1st ) ) {
		assert( FALSE );
		return FALSE;
	}
	pCLInfo = m_containerCanvasLineInfo[ uCLIndex1st ];
	//
	if ( !_GetBackwardStuffObjIds( uStuffObj1st, containerIdBackward ) ) {
		assert( FALSE );
		return FALSE;
	}
	// get containerIdNeedCalc
	ClipIds( containerIdBackward, containerStuffObjIdNeedErase, containerIdNeedCalc );
	//
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( containerIdNeedCalc, containerStuffObjNeedCalc ) ) {
		assert( FALSE );
		return FALSE;
	}
	// clear backward stuff objects position information.
	if ( !_ClearBackwardStuffObjPosInfo( uStuffObj1st ) ) {
		assert( FALSE );
		return FALSE;
	}
	//
	if ( m_containerCanvasLineInfo.size() == 0 ) {
		_PushBackNewLine();
	}

	//
	_FlushUselessBackground();

	//
	_CalcStuffObjPosition( containerStuffObjNeedCalc );

	// update "m_sizeCanvas" & "memory bitmap" in HMEditorCanvas.
	if ( !_GetCanvasWidth( uCanvasWidth ) )
		return FALSE;
	if ( !_CalcCanvasHeight( uCanvasHeight ) ) 
		return FALSE;
	SIZE newCanvasSize;

	newCanvasSize.cx = uCanvasWidth;
	newCanvasSize.cy = uCanvasHeight;
	m_pEditorRoot->m_pEditorView->GetCanvas()->_SetCanvasSize( newCanvasSize );

	return TRUE;
}

void HMEditorLayoutEngine::_OnHMEDITORDATA_EVENT_ZOOMSCALE_CHANGE( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_ZOOMSCALE_CHANGE ) {
		assert( FALSE );
		return;
	}
	unsigned int uZoomScaleNew;
	RECT rcViewWnd;

	uZoomScaleNew = (unsigned int)pEventParam;

	if ( uZoomScaleNew == m_uZoomScaleCur )
		return;
	m_uZoomScaleCur = uZoomScaleNew;
	
	m_pEditorRoot->m_pEditorView->GetRect( rcViewWnd );
	if ( rcViewWnd.left >= rcViewWnd.right )
		return;
	
	CalcAllStuffObjPosition( rcViewWnd.right - rcViewWnd.left );
}

void HMEditorLayoutEngine::_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_ERASING_STUFFOBJS ) {
		assert( FALSE );
		return;
	}
	stuffobjid_container_type* pContainerIdNeedErase = NULL;

	// 
	pContainerIdNeedErase = ( stuffobjid_container_type* )pEventParam;
	if ( !pContainerIdNeedErase ) {
		assert( FALSE );
		return;
	}

	// maybe the stuff object been erase, but the caret position is in the sutff, so canvas size changing will need recalculate caret poisiton.
	m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkCaretEngineExitNeutralGear( m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	_EraseStuffObjPosition( *pContainerIdNeedErase );
}

void HMEditorLayoutEngine::_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	StuffObjBase* pStuffObj = NULL;

	pStuffObj = (StuffObjBase*)pEventParam;
	// maybe the stuff object been erase, but the caret position is in the sutff, so canvas size changing will need recalculate caret poisiton.
	m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkCaretEngineExitNeutralGear( m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	_EraseStuffObjPosition( pStuffObj );
}

BOOL HMEditorLayoutEngine::_ClearBackwardStuffObjPosInfoByIndex( unsigned int uIndexStuffObjStartClear ) {
	canvaslineinfo_container_type::iterator itCLInfo, iendCLInfo, itCLInfoDelBegin;
	CanvasLineInfo* pCLInfo = NULL;
	BOOL bFind = FALSE;
	unsigned int uStuffObjSum = 0;
	CanvasLineInfo::stuffobjid_container_type::iterator itStuffObjId, iendStuffObjId;
	unsigned int uStuffObjIdLast;
	StuffObjBase* pStuffObj = NULL;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	
	bFind = FALSE;
	uStuffObjSum = 0;
	iendCLInfo = m_containerCanvasLineInfo.end();
	itCLInfoDelBegin = iendCLInfo;
	for ( itCLInfo = m_containerCanvasLineInfo.begin(); itCLInfo<iendCLInfo; ++itCLInfo ) {
		pCLInfo = *itCLInfo;
		if ( bFind ) {
			delete pCLInfo;
			pCLInfo = NULL;
			continue;
		} else {
			iendStuffObjId = pCLInfo->m_containerStuffObjId.end();
			for ( itStuffObjId = pCLInfo->m_containerStuffObjId.begin(); itStuffObjId<iendStuffObjId; ++itStuffObjId ) {
				if ( uIndexStuffObjStartClear == uStuffObjSum ) {
					if ( ( uStuffObjSum != 0 ) && ( uStuffObjIdLast == *itStuffObjId ) ) {
						continue;
					}
					bFind = TRUE;
					pCLInfo->m_containerStuffObjId.erase( itStuffObjId, iendStuffObjId );
					if ( pCLInfo->m_containerStuffObjId.size() == 0 ) {
						delete pCLInfo; 
						pCLInfo = NULL;
						itCLInfoDelBegin = itCLInfo;
					} else {
						itCLInfoDelBegin = itCLInfo + 1;
						// recalc pCLInfo->m_uEndPosition
						if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( pCLInfo->m_containerStuffObjId[ pCLInfo->m_containerStuffObjId.size() - 1 ], &pStuffObj ) ) {
							assert( FALSE );
							return FALSE;
						}
						if ( !pStuffObj || pStuffObj->GetSSLInfoCount() == 0 ) {
							assert( FALSE );
							return FALSE;
						}
						pSSLInfo = pStuffObj->GetSSLInfo( pStuffObj->GetSSLInfoCount() - 1 );
						if ( !pSSLInfo ) {
							assert( FALSE );
							return FALSE;
						}
						assert( m_containerCanvasLineInfo[ pSSLInfo->m_uLineIndex ] == pCLInfo );
						pCLInfo->m_uEndPosition = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
						// recalc canvas line height.
						_ReCalcCanvasLineHeight( pCLInfo );
					}
					break;
				}
				//
				if ( ( uStuffObjSum != 0 ) && ( uStuffObjIdLast == *itStuffObjId ) ) {
					continue;
				}
				uStuffObjIdLast = *itStuffObjId;
				++uStuffObjSum;
			}
		}
	}

	//
	m_containerCanvasLineInfo.erase( itCLInfoDelBegin, iendCLInfo );
	return bFind;
}

BOOL HMEditorLayoutEngine::_ClearBackwardStuffObjPosInfo( unsigned int idStuffObjStartClear ) {
	canvaslineinfo_container_type::iterator itCLInfo, iendCLInfo, itCLInfoDelBegin;
	CanvasLineInfo* pCLInfo = NULL;
	BOOL bFind = FALSE;
	CanvasLineInfo::stuffobjid_container_type::iterator itStuffObjId, iendStuffObjId;
	StuffObjBase* pStuffObj = NULL;
	StuffSegmentLocationInfo* pSSLInfo = NULL;

	bFind = FALSE;
	iendCLInfo = m_containerCanvasLineInfo.end();
	itCLInfoDelBegin = iendCLInfo;
	for ( itCLInfo = m_containerCanvasLineInfo.begin(); itCLInfo<iendCLInfo; ++itCLInfo ) {
		pCLInfo = *itCLInfo;
		if ( bFind ) {
			delete pCLInfo;
			continue;
		} else {
			iendStuffObjId = pCLInfo->m_containerStuffObjId.end();
			for ( itStuffObjId = pCLInfo->m_containerStuffObjId.begin(); itStuffObjId<iendStuffObjId; ++itStuffObjId ) {
				if ( *itStuffObjId == idStuffObjStartClear ) {
					bFind = TRUE;
					pCLInfo->m_containerStuffObjId.erase( itStuffObjId, iendStuffObjId );
					if ( pCLInfo->m_containerStuffObjId.size() == 0 ) {
						delete pCLInfo;
						pCLInfo = NULL;
						itCLInfoDelBegin = itCLInfo;
					} else {
						itCLInfoDelBegin = itCLInfo+1;
						// recalc pCLInfo->m_uEndPosition
						if ( m_pEditorRoot->m_pEditorData->GetStuffObjById( idStuffObjStartClear, &pStuffObj ) ) {
							assert( pStuffObj );
							pSSLInfo = pStuffObj->GetSSLInfo( 0 );
							assert( pSSLInfo );
							pCLInfo->m_uEndPosition = pSSLInfo->m_uPosStart;
						}
						// recalc canvas line height.
						_ReCalcCanvasLineHeight( pCLInfo );
					}
					break;
				}
			}
		}
	}
	//
	m_containerCanvasLineInfo.erase( itCLInfoDelBegin, iendCLInfo );

	return bFind;
}

void HMEditorLayoutEngine::_ReCalcCanvasLineHeight( CanvasLineInfo* pCLInfo ) {
	if ( !pCLInfo )
		return;
	CanvasLineInfo::stuffobjid_container_type::iterator itStuffObjId, iendStuffObjId;
	HMEditorData::stuffobj_container_type containerStuffObj;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	unsigned int uHeightCanvasLine;
	
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( pCLInfo->m_containerStuffObjId, containerStuffObj ) )
		return;
	uHeightCanvasLine = 0;
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		uHeightCanvasLine = max( uHeightCanvasLine, (*itStuffObj)->GetHeight() );
	}
	pCLInfo->m_uHeight = uHeightCanvasLine;
}

BOOL HMEditorLayoutEngine::_EraseStuffObjPosition( StuffObjBase* pStuffObj ) {
	if ( !pStuffObj ) return FALSE;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLInfoIndex;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	std::deque< unsigned int > containerStuffObjId;
	HMEditorData::stuffobj_container_type containerStuffObj;
	unsigned int uCanvasWidth;
	unsigned int uCanvasHeight;

	if ( !_Get1stCLInfoByStuffObjId( pStuffObj->GetId(), &pCLInfo, uCLInfoIndex ) )
		return FALSE;
	if ( !pStuffObj->_GetSSLInfoByCLIndex( uCLInfoIndex, &pSSLInfo ) )
		return FALSE;
	
	//// save all stuff object's Id which need to be calculate position.
	m_pEditorRoot->m_pEditorData->_GetAllBackwardStuffObj( pStuffObj->GetId(), containerStuffObj );
	
	//
	if ( !_ClearBackwardStuffObjPosInfo( pStuffObj->GetId() ) )
		return FALSE;
	
	//
	if ( m_containerCanvasLineInfo.size() == 0 ) {
		_PushBackNewLine();
	}

	//
	_FlushUselessBackground();
	
	//
	_CalcStuffObjPosition( containerStuffObj );

	// update "m_sizeCanvas" & "memory bitmap" in HMEditorCanvas.
	if ( !_GetCanvasWidth( uCanvasWidth ) )
		return FALSE;
	if ( !_CalcCanvasHeight( uCanvasHeight ) )
		return FALSE;
	SIZE newCanvasSize;
	
	newCanvasSize.cx = uCanvasWidth;
	newCanvasSize.cy = uCanvasHeight;
	m_pEditorRoot->m_pEditorView->GetCanvas()->_SetCanvasSize( newCanvasSize );
	
	return TRUE;
}

BOOL HMEditorLayoutEngine::_Get1stCLInfoByStuffObjId( unsigned int idStuffObj, CanvasLineInfo** ppCLInfo, unsigned int& uIndexCLInfo ) {
	canvaslineinfo_container_type::iterator itCLInfo, iendCLInfo;
	CanvasLineInfo* pCLInfo = NULL;
	CanvasLineInfo::stuffobjid_container_type::iterator itStuffObjId, iendStuffObjId;
	unsigned int uIndexTmp;

	uIndexTmp = 0;
	iendCLInfo = m_containerCanvasLineInfo.end();
	for ( itCLInfo = m_containerCanvasLineInfo.begin(); itCLInfo<iendCLInfo; ++itCLInfo ) {
		pCLInfo = *itCLInfo;
		assert( pCLInfo );
		if ( !pCLInfo ) {
			++uIndexTmp;
			continue;
		}
		iendStuffObjId = pCLInfo->m_containerStuffObjId.end();
		for ( itStuffObjId = pCLInfo->m_containerStuffObjId.begin(); itStuffObjId<iendStuffObjId; ++itStuffObjId ) {
			if ( *itStuffObjId == idStuffObj ) {
				*ppCLInfo = pCLInfo;
				uIndexCLInfo = uIndexTmp;
				return TRUE;
			}
		}
		++uIndexTmp;
	}
	
	return FALSE;
}

void ClipIds( const HMEditorLayoutEngine::stuffobjid_container_type& containerIdSrc, const HMEditorLayoutEngine::stuffobjid_container_type& containerIdNeedClip, HMEditorLayoutEngine::stuffobjid_container_type& containerIdDest ) {
	HMEditorLayoutEngine::stuffobjid_container_type::iterator itIdNeedClip, iendIdNeedClip;
	HMEditorLayoutEngine::stuffobjid_container_type::const_iterator citIdSrc, ciendIdSrc;
	HMEditorLayoutEngine::stuffobjid_container_type containerIdTmp;
	
	containerIdTmp = containerIdNeedClip;
	ciendIdSrc = containerIdSrc.end();
	for ( citIdSrc = containerIdSrc.begin(); citIdSrc!=ciendIdSrc; ++citIdSrc ) {
		iendIdNeedClip = containerIdTmp.end();
		for ( itIdNeedClip = containerIdTmp.begin(); itIdNeedClip!=iendIdNeedClip; ++itIdNeedClip ) {
			if ( *itIdNeedClip == *citIdSrc )
				break;
		}
		if ( itIdNeedClip != iendIdNeedClip ) {
			containerIdTmp.erase( itIdNeedClip );
		} else {
			containerIdDest.push_back( *citIdSrc );
		}
	}
}

BOOL IntersectIds( const HMEditorLayoutEngine::stuffobjid_container_type& containerIdLHV, const HMEditorLayoutEngine::stuffobjid_container_type& containerIdRHV, HMEditorLayoutEngine::stuffobjid_container_type& containerIdDest ) {
	HMEditorLayoutEngine::stuffobjid_container_type::const_iterator citIdLHV, ciendIdLHV;
	HMEditorLayoutEngine::stuffobjid_container_type::iterator itIdRHV, iendIdRHV;
	HMEditorLayoutEngine::stuffobjid_container_type containerIdRHVTmp;

	containerIdRHVTmp = containerIdRHV;
	ciendIdLHV = containerIdLHV.end();
	for ( citIdLHV = containerIdLHV.begin(); citIdLHV!=ciendIdLHV; ++citIdLHV )
	{
		iendIdRHV = containerIdRHVTmp.end();
		for ( itIdRHV = containerIdRHVTmp.begin(); itIdRHV!=iendIdRHV; ++itIdRHV )
		{
			if ( *citIdLHV == *itIdRHV ) {
				containerIdDest.push_back( *citIdLHV );
				containerIdRHVTmp.erase( itIdRHV );
				break;
			}
		}
	}
	
	return ( containerIdDest.size() > 0 );
}

BOOL HMEditorLayoutEngine::CreatePosObj( unsigned int uXPosInCanvas, unsigned int uYPosInCanvas, PosObjBase** ppPosObjNew ) {
	if ( !ppPosObjNew || ( uXPosInCanvas < 0 ) || ( uYPosInCanvas < 0 ) ) {
		assert( FALSE );
		return FALSE;
	}
	const CanvasLineInfo* pCLInfoHit = NULL;
	unsigned int uCLIndexHit;
	unsigned int uCLCount;
	StuffObjBase* pStuffObjHit = NULL;
	unsigned int uStuffObjId;
	unsigned int uStuffObjCountInLine;
	unsigned int uStuffObjHitIndex;
	PosObjBase* pPosObjNew = NULL;
	const StuffSegmentLocationInfo* pSSLInfo = NULL;
	
	// get pCLInfoHit and uCLIndexHit.
	if ( !_HitTest( uYPosInCanvas, &pCLInfoHit, &uCLIndexHit ) ) {
		uCLCount = m_containerCanvasLineInfo.size();
		if ( uCLCount == 0 ) {
			assert( FALSE );
			return FALSE;
		}
		pCLInfoHit = m_containerCanvasLineInfo[ uCLCount - 1 ];
		uCLIndexHit = uCLCount - 1;
	}
	
	// get pStuffObjHit.
	if ( !_HitTest( uCLIndexHit, uXPosInCanvas, &pStuffObjHit ) ) {
		uStuffObjCountInLine = pCLInfoHit->m_containerStuffObjId.size();
		if ( uStuffObjCountInLine == 0 ) {
			assert( uCLIndexHit == 0 );
			*ppPosObjNew = new CPosObjBegin();
			return TRUE;
		}
		uStuffObjId = pCLInfoHit->m_containerStuffObjId[ uStuffObjCountInLine - 1 ];
		if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjId, &pStuffObjHit ) ) {
			assert( FALSE );
			return FALSE;
		}
	}
	
	//
	pPosObjNew = pStuffObjHit->CreatePosObj( uCLIndexHit, uXPosInCanvas, m_pEditorRoot );
	if ( !pPosObjNew ) {
		pSSLInfo = pStuffObjHit->GetSSLInfoByCLIndex( uCLIndexHit );
		if ( !pSSLInfo ) {
			assert( FALSE );
			return FALSE;
		}
		if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( pStuffObjHit->GetId(), uStuffObjHitIndex ) ) {
			assert( FALSE );
			return FALSE;
		}
		if ( uXPosInCanvas >= ( pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace/2 ) ) {
			pPosObjNew = new CPosObjStone( uStuffObjHitIndex, CPosObjStone::ESIDETYPE_RIGHT );
		} else {
			pPosObjNew = new CPosObjStone( uStuffObjHitIndex, CPosObjStone::ESIDETYPE_LEFT );
		}
	}
	
	*ppPosObjNew = pPosObjNew;
	return TRUE;
}