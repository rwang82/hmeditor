#include "stdafx.h"
#include "StuffObjLineFeed.h"
#include "HMEditorCanvas.h"
#include "HMEditorMisc.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorDefs.h"
#include "HMEditorCfgParam.h"
#include "PositionObj.h"
#include "CaretObjStone.h"
#include "DataExportJson.h"
#include <assert.h>

CStuffObjLineFeed::CStuffObjLineFeed( HMEditorCanvas* pEditorCanvas, HMEditorLayoutEngine* pEditorLayoutEngine, unsigned int uZoomScale )
: m_uHeight( GetCanvasFontCellHeight( pEditorCanvas, uZoomScale ) )
, m_pEditorLayoutEngine( pEditorLayoutEngine )
, m_bSelected( FALSE )
, m_uZoomScaleCur( uZoomScale ) {
}

CStuffObjLineFeed::~CStuffObjLineFeed() {}

unsigned int CStuffObjLineFeed::GetHeight() {
	return max( 1, m_uHeight*m_uZoomScaleCur/ZOOMSCALE_RAW );
}

unsigned int CStuffObjLineFeed::GetLength() {
	return 0;
}

BOOL CStuffObjLineFeed::CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObjBegin || !pPosObjEnd || !pEditorRoot || !ppStuffObjClone ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !IsInRange( pPosObjBegin, pPosObjEnd, pEditorRoot ) )
		return FALSE;
	//
	*ppStuffObjClone = new CStuffObjLineFeed( pEditorRoot->m_pEditorView->GetCanvas(), pEditorRoot->m_pEditorLayoutEngine, m_uZoomScaleCur );
	return TRUE;
}

void CStuffObjLineFeed::Accept( CDataExportJson* pDataExport ) const {
	if ( !pDataExport || !pDataExport->m_pPosObjForward || !pDataExport->m_pPosObjBackward ) {
		assert( FALSE );
		return;
	}
	Json::Value nodeData;
	Json::Value nodeLineFeed;

	if ( !IsInRange( pDataExport->m_pPosObjForward, pDataExport->m_pPosObjBackward, pDataExport->m_pEditorRoot ) )
		return;
	//
	nodeData = Json::nullValue;
	nodeLineFeed["type"] = "linefeed";
	nodeLineFeed["data"] = nodeData;
	Json::Value& nodeDatas = pDataExport->GetDatasNode();
	nodeDatas.append( nodeLineFeed );
}

void CStuffObjLineFeed::Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View ) {
	if ( !pEditorRoot || !pEditorCanvas )
		return;
	if ( m_containerSLInfo.size() != 1 ) {
		assert( FALSE );
		return;
	}
	RECT rcDrawLineFeed;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	unsigned int uCLIndexDraw;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLTop;
	unsigned int uStuffObjIdLastLineEnd;
	StuffObjBase* pStuffObjLastLineEnd;
	unsigned int uDrawLineFeedHeight = 0;

	pSSLInfo = m_containerSLInfo[ 0 ];
	if ( pSSLInfo->m_uLineIndex == 0 ) {
		assert( FALSE ); // now, we define the line feed at the head of second line.
		return;
	}
	uCLIndexDraw = pSSLInfo->m_uLineIndex - 1;
	pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndexDraw );
	if ( !pCLInfo ) {
		assert( FALSE );
		return;
	}
	// get uCLTop
	if ( !pEditorRoot->m_pEditorLayoutEngine->GetLineTopPositon( uCLIndexDraw, uCLTop ) ) {
		assert( FALSE );
		return;
	}
	// get uDrawLineFeedHeight
	uDrawLineFeedHeight = pCLInfo->m_uHeight;
	if ( pCLInfo->m_containerStuffObjId.size() > 0 ) {
		uStuffObjIdLastLineEnd = pCLInfo->m_containerStuffObjId[ pCLInfo->m_containerStuffObjId.size() - 1 ];
		if ( !pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjIdLastLineEnd, &pStuffObjLastLineEnd ) ) {
			assert( FALSE );
			return;
		}
		uDrawLineFeedHeight = pStuffObjLastLineEnd->GetHeight();
	}
	
	rcDrawLineFeed.top = uCLTop + pCLInfo->m_uHeight - uDrawLineFeedHeight;
	rcDrawLineFeed.bottom = rcDrawLineFeed.top + uDrawLineFeedHeight;
	rcDrawLineFeed.left = pCLInfo->m_uEndPosition;
	rcDrawLineFeed.right = rcDrawLineFeed.left + LINEFEED_SHOW_WIDTH;
	
	if ( m_bSelected ) {
		pEditorCanvas->FillRect( rcDrawLineFeed, pEditorRoot->m_pEditorCfgParam->GetClrLineFeedSelBk(), bUpdate2View );
	} else {
		pEditorCanvas->FillRect( rcDrawLineFeed, pEditorCanvas->GetBkColor(), bUpdate2View );
	}
	
	return;
}

void CStuffObjLineFeed::_DeleteLocationMetaData( void* pMetaData ) {
	return; //do nothing.
}

void CStuffObjLineFeed::_MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged ) {
	unsigned int uStuffObjIndexCur;
	unsigned int uStuffObjIndexBegin;
	unsigned int uStuffObjIndexEnd;
	
	// get uStuffObjIndexCur
	if ( !pEditorRoot->m_pEditorData->GetStuffObjIndex( m_idStuffObj, uStuffObjIndexCur ) ) {
		assert( FALSE );
		return;
	}
	// get uStuffObjIndexBegin
	if ( !pPosObjForward->HitTest( uStuffObjIndexBegin, pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	// get uStuffObjIndexEnd
	if ( !pPosObjBackward->HitTest( uStuffObjIndexEnd, pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	assert( ( uStuffObjIndexCur >= uStuffObjIndexBegin )
		&& ( uStuffObjIndexCur <= uStuffObjIndexEnd ) );
	//
	if ( uStuffObjIndexCur < uStuffObjIndexBegin || uStuffObjIndexCur > uStuffObjIndexEnd ) {
		_ClearPickDistrict();
		return;
	} 
	
	if ( m_bSelected ) {
		bStateChanged = FALSE;
	} else {
		bStateChanged = TRUE;
	}
	//
	m_bSelected = TRUE;
	

	return;
}

CaretObjBase* CStuffObjLineFeed::_CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {
	unsigned int uSSLInfoCount;
	StuffSegmentLocationInfo* pSSLInfo = NULL;

	uSSLInfoCount = GetSSLInfoCount();
	if ( uSSLInfoCount == 0 ) {
		assert( FALSE );
		return NULL;
	}
	pSSLInfo = GetSSLInfo( 0 );
	if ( pSSLInfo->m_uLineIndex == uLineNum ) {
		return new CaretObjStone( pEditorRoot, xPosHitInCanvas, m_idStuffObj, CaretObjStone::ESIDETYPE_BACKWORD );
	} else if ( pSSLInfo->m_uLineIndex == uLineNum + 1 ) {
		return new CaretObjStone( pEditorRoot, xPosHitInCanvas, m_idStuffObj, CaretObjStone::ESIDETYPE_FORWARD );
	}
	
	assert( FALSE );
	return NULL;
}

PosObjBase* CStuffObjLineFeed::_CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {
	unsigned int uStuffObjIndex;
	unsigned int uSSLInfoCount;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	
	uSSLInfoCount = GetSSLInfoCount();
	if ( uSSLInfoCount == 0 ) {
		assert( FALSE );
		return NULL;
	}
	pSSLInfo = GetSSLInfo( 0 );
	//
	if ( !pEditorRoot->m_pEditorData->GetStuffObjIndex( m_idStuffObj, uStuffObjIndex ) ) {
		assert( FALSE );
		return NULL;
	}
	//
	if ( pSSLInfo->m_uLineIndex == uLineNum ) {
		return new CPosObjStone( uStuffObjIndex, CPosObjStone::ESIDETYPE_RIGHT );
	} else if ( pSSLInfo->m_uLineIndex == uLineNum + 1 ) {
		return new CPosObjStone( uStuffObjIndex, CPosObjStone::ESIDETYPE_LEFT );
	}

	assert( FALSE );
	return NULL;
}

void CStuffObjLineFeed::_SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot ) {

}

void CStuffObjLineFeed::_SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot ) {
	m_uZoomScaleCur = uZoomScale;
}

void CStuffObjLineFeed::_ClearPickDistrict() {
	m_bSelected = FALSE;
	return;
}

BOOL CStuffObjLineFeed::_CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData ) {
	uSpaceEat = 0;
	return TRUE;
}

BOOL CStuffObjLineFeed::_IsNeedNewCanvasLine( unsigned int uCurPosStart, unsigned int uSpaceOffer, unsigned int uSpaceNeed ) {
	return TRUE;
}

BOOL CStuffObjLineFeed::GetBeginPos( unsigned int& uCLIndex, unsigned int& uXPosInCanvas ) const{
	if ( m_containerSLInfo.size() == 0 )
		return FALSE;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	CanvasLineInfo* pCLInfoUpLevel = NULL;

	pSSLInfo = m_containerSLInfo[ 0 ];
	if ( pSSLInfo->m_uLineIndex == 0 ) {
		uCLIndex = 0;
		uXPosInCanvas = pSSLInfo->m_uPosStart;
		return TRUE;
	}
	assert( pSSLInfo->m_uPosStart == 0 );
	pCLInfoUpLevel = m_pEditorLayoutEngine->GetCanvasLineInfo( pSSLInfo->m_uLineIndex - 1 );

	//
	uCLIndex = pSSLInfo->m_uLineIndex - 1;
	uXPosInCanvas = pCLInfoUpLevel->m_uEndPosition;
	return TRUE;
}

BOOL CStuffObjLineFeed::_IsNeedMoreSpace( unsigned int& uSpaceNeed ) {
	uSpaceNeed = 0;
	return ( m_containerSLInfo.size() == 0 );
}