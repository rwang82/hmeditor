#include "stdafx.h"
#include "CaretObjStone.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorMisc.h"
#include "HMEditorCfgParam.h"
#include "StuffObjLineFeed.h"
#include "StuffObjBase.h"
#include <assert.h>

CaretObjStone::CaretObjStone( HMEditorRoot* pEditorRoot, unsigned int uXPosHitTest, unsigned int uStuffObjId, ENUMSIDETYPE eSide )
: CaretObjBase( pEditorRoot, uXPosHitTest )
, m_uStuffObjId( uStuffObjId )
, m_eSide( eSide ) {}

CaretObjStone::~CaretObjStone() {}


BOOL CaretObjStone::CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas ) {
	HMEditorCaretEngine* pEditorCaretEngine = NULL;
	HMEditorData* pEditorData = NULL;
	HMEditorView* pEditorView = NULL;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
	StuffObjBase* pStuffObj = NULL;
	unsigned int uSSLInfoCount;
	unsigned int uCaretXPosInCanvas;
	unsigned int uCLIndex;
	unsigned int uLineTopPos;
	CanvasLineInfo* pCLInfo = NULL;

	pEditorCaretEngine = m_pEditorRoot->m_pEditorCaretEngine;
	if ( !pEditorCaretEngine )
		return FALSE;
	pEditorData = m_pEditorRoot->m_pEditorData;
	pEditorView = m_pEditorRoot->m_pEditorView;
	pEditorLayoutEngine = m_pEditorRoot->m_pEditorLayoutEngine;
	if ( !pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObj ) )
		return FALSE;
	assert( pStuffObj );
	if ( !pStuffObj ) 
		return FALSE;
	
	//
	uSSLInfoCount = pStuffObj->GetSSLInfoCount();
	if ( uSSLInfoCount == 0 )
		return FALSE;
	uCaretXPosInCanvas = 0;
	switch ( m_eSide )
	{
	case ESIDETYPE_FORWARD:
		{
			if ( !pStuffObj->GetBeginPos( uCLIndex, uCaretXPosInCanvas ) ) {
				assert( FALSE );
				return FALSE;
			}
		}
		break;
	case ESIDETYPE_BACKWORD:
		{
			if ( !pStuffObj->GetEndPos( uCLIndex, uCaretXPosInCanvas ) ) {
				assert( FALSE );
				return FALSE;
			}
		}
		break;
	default:
		return FALSE;
		break;
	}
	//
	pCLInfo = pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
	// when deleting stuff object will clear canvas line info first. so pCLInfo maybe is NULL.
	//assert( pCLInfo ); 
	if ( !pCLInfo )
		return FALSE;
	if ( !pEditorLayoutEngine->GetLineTopPositon( uCLIndex, uLineTopPos ) )
		return FALSE;
	uCaretHeightInCanvas = GetCanvasFontCellHeight( pEditorView->GetCanvas(), m_pEditorRoot->m_pEditorCfgParam->GetZoomScale() );
	
	//
	ptCaretInCanvas.x = uCaretXPosInCanvas;
	ptCaretInCanvas.y = uLineTopPos + pCLInfo->m_uHeight - uCaretHeightInCanvas;
	
	return TRUE;
}

//BOOL CaretObjStone::CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas ) {
//	if ( !m_pEditorRoot ) return FALSE;
//	HMEditorCaretEngine* pEditorCaretEngine = NULL;
//	HMEditorData* pEditorData = NULL;
//	HMEditorView* pEditorView = NULL;
//	StuffObjBase* pStuffObj = NULL;
//	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
//	StuffSegmentLocationInfo* pSSLInfo = NULL;
//	unsigned int uSSLInfoCount;
//	unsigned int uLineTopPos;
//	unsigned int uCaretXPosInCanvas = 0;
//	unsigned int uCLIndex;
//	CanvasLineInfo* pCLInfo = NULL;
//
//	pEditorCaretEngine = m_pEditorRoot->m_pEditorCaretEngine;
//	if ( !pEditorCaretEngine )
//		return FALSE;
//	pEditorData = m_pEditorRoot->m_pEditorData;
//	pEditorView = m_pEditorRoot->m_pEditorView;
//	pEditorLayoutEngine = m_pEditorRoot->m_pEditorLayoutEngine;
//	if ( !pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObj ) )
//		return FALSE;
//	assert( pStuffObj );
//	if ( !pStuffObj ) 
//		return FALSE;
//	
//	//
//	uSSLInfoCount = pStuffObj->GetSSLInfoCount();
//	if ( uSSLInfoCount == 0 )
//		return FALSE;
//	uCaretXPosInCanvas = 0;
//	switch ( m_eSide )
//	{
//	case ESIDETYPE_FORWARD:
//		{
//			if ( !pStuffObj->GetBeginPos( uCLIndex, uCaretXPosInCanvas ) ) {
//				assert( FALSE );
//				return FALSE;
//			}
//		}
//		break;
//	case ESIDETYPE_BACKWORD:
//		{
//			if ( !pStuffObj->GetEndPos( uCLIndex, uCaretXPosInCanvas ) ) {
//				assert( FALSE );
//				return FALSE;
//			}
//		}
//		break;
//	default:
//		return FALSE;
//		break;
//	}
//	//
//	pCLInfo = pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
//	// when deleting stuff object will clear canvas line info first. so pCLInfo maybe is NULL.
//	//assert( pCLInfo ); 
//	if ( !pCLInfo )
//		return FALSE;
//	if ( !pEditorLayoutEngine->GetLineTopPositon( uCLIndex, uLineTopPos ) )
//		return FALSE;
//
//	// calc uCaretHeightInCanvas
//	if ( pStuffObj->GetType() == STUFFOBJTYPE_LINEFEED ) {
//		switch ( m_eSide )
//		{
//		case ESIDETYPE_FORWARD:
//			{
//				unsigned int uStuffObjIdLineEnd;
//				StuffObjBase* pStuffObjLineEnd = NULL;
//				
//				if ( pCLInfo->m_containerStuffObjId.size() == 0 ) {
//					uCaretHeightInCanvas = pCLInfo->m_uHeight;
//				} else {
//					uStuffObjIdLineEnd = pCLInfo->m_containerStuffObjId[ pCLInfo->m_containerStuffObjId.size() - 1 ];
//					if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjIdLineEnd, &pStuffObjLineEnd ) ) {
//						assert( FALSE );
//						uCaretHeightInCanvas = pCLInfo->m_uHeight;
//					} else {
//						uCaretHeightInCanvas = pStuffObjLineEnd->GetHeight();
//					}
//				}
//			}
//			break;
//		case ESIDETYPE_BACKWORD:
//			{
//				unsigned int uStuffObjIdLineBegin;
//				StuffObjBase* pStuffObjLineBegin = NULL;
//
//				if ( pCLInfo->m_containerStuffObjId.size() == 0 ) {
//					uCaretHeightInCanvas = pCLInfo->m_uHeight;
//				} else if ( pCLInfo->m_containerStuffObjId.size() == 1 ){
//					uStuffObjIdLineBegin = pCLInfo->m_containerStuffObjId[ 0 ];
//					assert( uStuffObjIdLineBegin == pStuffObj->GetId() );
//					uCaretHeightInCanvas = pStuffObj->GetHeight();
//				} else {
//					uStuffObjIdLineBegin = pCLInfo->m_containerStuffObjId[ 1 ];
//					if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjIdLineBegin, &pStuffObjLineBegin ) ) {
//						assert( FALSE );
//						uCaretHeightInCanvas = pCLInfo->m_uHeight;
//					} else {
//						uCaretHeightInCanvas = pStuffObjLineBegin->GetHeight();
//					}
//				}
//			}
//			break;
//		default:
//			{
//				assert( FALSE );
//				uCaretHeightInCanvas = pStuffObj->GetHeight();
//			}
//			break;
//		}
//	} else {
//		uCaretHeightInCanvas = pStuffObj->GetHeight();
//	}
//	//
//	ptCaretInCanvas.x = uCaretXPosInCanvas;
//	ptCaretInCanvas.y = uLineTopPos + pCLInfo->m_uHeight - uCaretHeightInCanvas;
//
//	return TRUE;
//}

BOOL CaretObjStone::GetInsertPoint( unsigned int& uStuffObjIndexInsertPoint ) {
	if ( !m_pEditorRoot ) return FALSE;
	unsigned int uCurStuffObjIndex;
	unsigned int uStuffObjCount;
	HMEditorData* pEditorData = NULL;

	pEditorData = m_pEditorRoot->m_pEditorData;
	uStuffObjCount = pEditorData->GetStuffObjCount();
	if ( !pEditorData->GetStuffObjIndex( m_uStuffObjId, uCurStuffObjIndex ) )
		return FALSE;
	switch ( m_eSide )
	{
	case ESIDETYPE_FORWARD:
		{
			uStuffObjIndexInsertPoint = uCurStuffObjIndex;
			return TRUE;
		}
		break;
	case ESIDETYPE_BACKWORD:
		{
			if ( uCurStuffObjIndex >= uStuffObjCount )
				return FALSE;
			uStuffObjIndexInsertPoint = uCurStuffObjIndex + 1;
			return TRUE;
		}
		break;
	default:
		break;
	}
	
	return FALSE;	
}

BOOL CaretObjStone::_MoveStep( ENUMDIRECTIONTYPE eDirection ) {
	switch ( eDirection )
	{
	case EDIRECTION_FORWARD:
		{
			StuffObjBase* pStuffObj = NULL;
			StuffSegmentLocationInfo* pSSLInfo = NULL;
			
			// set new m_eSide
			if ( m_eSide == ESIDETYPE_FORWARD )
				return FALSE;
			m_eSide = ESIDETYPE_FORWARD;

			// update m_uXPosHitTest.
			if ( m_pEditorRoot->m_pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObj ) ) {
				pSSLInfo = pStuffObj->GetSSLInfo( 0 );
				assert( pSSLInfo );
				if ( pSSLInfo ) {
					m_uXPosHitTest = pSSLInfo->m_uPosStart;
				} else {
					assert( FALSE );
				}
			} else {
				assert( FALSE );
			}

			return TRUE;
		}
		break;
	case EDIRECTION_BACKWORD:
		{
			StuffObjBase* pStuffObj = NULL;
			StuffSegmentLocationInfo* pSSLInfo = NULL;
			unsigned int uSSLInfoCount = 0;

			// set new m_eSide
			if ( m_eSide == ESIDETYPE_BACKWORD )
				return FALSE;
			m_eSide = ESIDETYPE_BACKWORD;

			// update m_uXPosHitTest.
			if ( m_pEditorRoot->m_pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObj ) ) {
				uSSLInfoCount = pStuffObj->GetSSLInfoCount();
				assert( uSSLInfoCount != 0 );
				if ( uSSLInfoCount == 0 )
					return TRUE;
				pSSLInfo = pStuffObj->GetSSLInfo( uSSLInfoCount - 1 );
				assert( pSSLInfo );
				if ( pSSLInfo ) {
					m_uXPosHitTest = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
				} else {
					assert( FALSE );
				}
			} else {
				assert( FALSE );
			}
			
			return TRUE;
		}
		break;
	default:
		assert( FALSE );
		return FALSE;
		break;
	}

	return TRUE;
}

PosObjBase* CaretObjStone::CreatePosObj() {
	unsigned int uStuffObjIndex = 0;

	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( m_uStuffObjId, uStuffObjIndex ) ) {
		assert( FALSE );
		return NULL;
	}
	
	return new CPosObjStone( uStuffObjIndex, ( m_eSide == ESIDETYPE_FORWARD ) ? CPosObjStone::ESIDETYPE_LEFT : CPosObjStone::ESIDETYPE_RIGHT );
}

BOOL CaretObjStone::GetHitStuffObjId( unsigned int& uStuffObjId ) {
	uStuffObjId = m_uStuffObjId;
	return TRUE;
}

BOOL CaretObjStone::GetDeletePoint( unsigned int& uStuffObjIndex ) {
	if ( !m_pEditorRoot ) return FALSE;
	unsigned int uCurStuffObjIndex;
	unsigned int uStuffObjCount;
	HMEditorData* pEditorData = NULL;

	pEditorData = m_pEditorRoot->m_pEditorData;
	uStuffObjCount = pEditorData->GetStuffObjCount();
	if ( !pEditorData->GetStuffObjIndex( m_uStuffObjId, uCurStuffObjIndex ) )
		return FALSE;
	switch ( m_eSide )
	{
	case ESIDETYPE_FORWARD:
		{
			if ( uCurStuffObjIndex >= uStuffObjCount )
				return FALSE;
			uStuffObjIndex = uCurStuffObjIndex;
			return TRUE;
		}
		break;
	case ESIDETYPE_BACKWORD:
		{
			if ( uCurStuffObjIndex + 1 >= uStuffObjCount )
				return FALSE;
			uStuffObjIndex = uCurStuffObjIndex + 1;
			return TRUE;
		}
		break;
	default:
		break;
	}

	return FALSE;
}

BOOL CaretObjStone::GetBackPoint( unsigned int& uStuffObjIndex ) {
	if ( !m_pEditorRoot ) return FALSE;
	unsigned int uCurStuffObjIndex;
	unsigned int uStuffObjCount;
	HMEditorData* pEditorData = NULL;

	pEditorData = m_pEditorRoot->m_pEditorData;
	uStuffObjCount = pEditorData->GetStuffObjCount();
	if ( !pEditorData->GetStuffObjIndex( m_uStuffObjId, uCurStuffObjIndex ) )
		return FALSE;
	switch ( m_eSide )
	{
	case ESIDETYPE_FORWARD:
		{
			if ( uCurStuffObjIndex == 0 )
				return FALSE;
			uStuffObjIndex = uCurStuffObjIndex - 1;
			return TRUE;
		}
		break;
	case ESIDETYPE_BACKWORD:
		{
			if ( uCurStuffObjIndex >= uStuffObjCount )
				return FALSE;
			uStuffObjIndex = uCurStuffObjIndex;
			return TRUE;
		}
		break;
	default:
		break;
	}

	return FALSE;
}