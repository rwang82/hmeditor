#include "stdafx.h"
#include "CaretObjEnd.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "FontDepository.h"
#include "HMEditorMisc.h"
#include <assert.h>
//
#ifndef DEFAULT_CARET_HEIGHT
#define DEFAULT_CARET_HEIGHT (16)
#endif //DEFAULT_CARET_HEIGHT
//
BOOL CaretObjEnd::CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas ) {
	if ( !m_pEditorRoot ) return FALSE;
	HMEditorCaretEngine* pEditorCaretEngine = NULL;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	HMEditorData* pEditorData = NULL;
	unsigned int uCLCount;
	unsigned int uCLIndex;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uStuffObjId;
	unsigned int uCLTopPos;
	StuffObjBase* pStuffObj = NULL;
	const StuffSegmentLocationInfo* pSSLInfo = NULL;

	pEditorCaretEngine = m_pEditorRoot->m_pEditorCaretEngine;
	if ( !pEditorCaretEngine ) 
		return FALSE;
	pEditorCanvas = pEditorCaretEngine->GetEditorView()->GetCanvas();
	pEditorLayoutEngine = pEditorCaretEngine->GetEditorLayoutEngine();
	pEditorData = pEditorCaretEngine->GetEditorData();
	uCLCount = pEditorLayoutEngine->GetCanvasLineCount();
	assert( uCLCount > 0 ); 
	if ( uCLCount == 0 ) return FALSE;
	uCLIndex = uCLCount - 1;
	pCLInfo = pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
	assert( pCLInfo );
	if ( !pCLInfo ) return FALSE;
	if ( !pEditorLayoutEngine->GetLineTopPositon( uCLIndex, uCLTopPos ) )
		return FALSE;
	//	
	if ( pCLInfo->m_containerStuffObjId.size() == 0 ) {
		// calculate uCaretHeightInCanvas
		//uCaretHeightInCanvas = GetCanvasFontHeight( pEditorCanvas );
		uCaretHeightInCanvas = ( pCLInfo->m_uHeight ) ? pCLInfo->m_uHeight : GetCanvasFontHeight( pEditorCanvas );

		// calculate ptCaretInCanvas
		ptCaretInCanvas.x = 0;
		ptCaretInCanvas.y = uCLTopPos;
		return TRUE;
	} else {
		uStuffObjId = pCLInfo->m_containerStuffObjId[ pCLInfo->m_containerStuffObjId.size() - 1 ];
		if ( !pEditorData->GetStuffObjById( uStuffObjId, &pStuffObj ) ) {		
			return FALSE;
		} else {
			pSSLInfo = pStuffObj->GetSSLInfoByCLIndex( uCLIndex );
			if ( !pSSLInfo )
				return FALSE;
			
			// calculate uCaretHeightInCanvas
			uCaretHeightInCanvas = GetCanvasFontHeight( pEditorCanvas );
			
			// calculate ptCaretInCanvas
			ptCaretInCanvas.x = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
			ptCaretInCanvas.y = uCLTopPos + pCLInfo->m_uHeight - uCaretHeightInCanvas;

			return TRUE;
		}
	}
	
	return FALSE;
}

BOOL CaretObjEnd::GetInsertPoint( unsigned int& uStuffObjIndexInsertPoint ) {
	if ( !m_pEditorRoot ) return FALSE;
	HMEditorData* pEditorData = NULL;

	pEditorData = m_pEditorRoot->m_pEditorData;
	assert( pEditorData );
	if ( !pEditorData ) return FALSE;
	uStuffObjIndexInsertPoint = pEditorData->GetStuffObjCount();
	return TRUE;
}

BOOL CaretObjEnd::_MoveStep( ENUMDIRECTIONTYPE eDirection ) {
	switch ( eDirection )
	{
	case EDIRECTION_FORWARD: 
		{
			return FALSE;
		}
	case EDIRECTION_BACKWORD:
		{
			return TRUE;
		}
	default:
		{
			assert( FALSE );
			return FALSE;
		}
		break;
	}

	assert( FALSE );
	return FALSE;
}

BOOL CaretObjEnd::GetHitStuffObjId( unsigned int& uStuffObjId ) {
	if ( !m_pEditorRoot ) return FALSE;
	HMEditorData* pEditorData = NULL;
	StuffObjBase* pStuffObj = NULL;
	unsigned int uSizeStuffObj = 0;

	pEditorData = m_pEditorRoot->m_pEditorData;
	assert( pEditorData );
	if ( !pEditorData ) return FALSE;
	uSizeStuffObj = pEditorData->GetStuffObjCount();
	if ( uSizeStuffObj == 0 ) return FALSE;
	pStuffObj = pEditorData->GetStuffObj( uSizeStuffObj - 1 );
	assert( pStuffObj );
	if ( !pStuffObj ) return FALSE;
	uStuffObjId = pStuffObj->GetId();

	return TRUE;
}

BOOL CaretObjEnd::GetBackPoint( unsigned int& uStuffObjIndex ) {
	if ( !m_pEditorRoot ) return FALSE;
	HMEditorData* pEditorData = NULL;

	pEditorData = m_pEditorRoot->m_pEditorData;
	assert( pEditorData );
	if ( !pEditorData || ( pEditorData->GetStuffObjCount() == 0 ) ) return FALSE;
	uStuffObjIndex = pEditorData->GetStuffObjCount() - 1;

	return TRUE;
}

BOOL CaretObjEnd::GetDeletePoint( unsigned int& uStuffObjIndex ) {
	return FALSE;
}