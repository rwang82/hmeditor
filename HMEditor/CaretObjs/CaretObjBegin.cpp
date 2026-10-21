#include "stdafx.h"
#include "CaretObjBegin.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorView.h"
#include "HMEditorMisc.h"
#include "HMEditorData.h"
#include "HMEditorCfgParam.h"
#include <assert.h>

BOOL CaretObjBegin::CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas ) {
	if ( !m_pEditorRoot ) return FALSE;
	HMEditorCaretEngine* pEditorCaretEngine = NULL;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
	HMEditorView* pEditorView = NULL;
	CanvasLineInfo* pCLInfo = NULL;

	pEditorCaretEngine = m_pEditorRoot->m_pEditorCaretEngine;
	if ( !pEditorCaretEngine )
		return FALSE;	
	pEditorLayoutEngine = m_pEditorRoot->m_pEditorLayoutEngine;
	pEditorView = m_pEditorRoot->m_pEditorView;
	pCLInfo = pEditorLayoutEngine->GetCanvasLineInfo( 0 );
	// get uCaretHeightInCanvas 
	if ( !pCLInfo || pCLInfo->m_uHeight == 0 ) 
		uCaretHeightInCanvas = GetCanvasFontCellHeight( pEditorView->GetCanvas(), m_pEditorRoot->m_pEditorCfgParam->GetZoomScale() );
	else
		uCaretHeightInCanvas = pCLInfo->m_uHeight;
	// get ptCaretInCanvas
	ptCaretInCanvas.x = 0;
	ptCaretInCanvas.y = 0;

	return TRUE;
}

BOOL CaretObjBegin::GetInsertPoint( unsigned int& uStuffObjIndexInsertPoint ) {
	
	uStuffObjIndexInsertPoint = 0;
	return TRUE;
}

BOOL CaretObjBegin::GetDeletePoint( unsigned int& uStuffObjIndex ) {
	if ( !m_pEditorRoot ) return FALSE;
	unsigned int uStuffObjCount = 0;

	uStuffObjCount = m_pEditorRoot->m_pEditorData->GetStuffObjCount();
	assert( uStuffObjCount == 0 );
	if ( uStuffObjCount == 0 )
		return FALSE;
	uStuffObjIndex = 1;
	return TRUE;
}

BOOL CaretObjBegin::GetBackPoint( unsigned int& uStuffObjIndex ) {
	return FALSE;
}

BOOL CaretObjBegin::_MoveStep( ENUMDIRECTIONTYPE eDirection ) {
	switch ( eDirection )
	{
	case EDIRECTION_FORWARD: 
		{
			return TRUE;
		}
	case EDIRECTION_BACKWORD:
		{
			return FALSE;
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

PosObjBase* CaretObjBegin::CreatePosObj() {
	return new CPosObjBegin();
}

BOOL CaretObjBegin::GetHitStuffObjId( unsigned int& uStuffObjId ) {
	if ( !m_pEditorRoot ) return FALSE;
	HMEditorData* pEditorData = NULL;
	unsigned int uSizeStuffObj = 0;
	StuffObjBase* pStuffObj = NULL;

	pEditorData = m_pEditorRoot->m_pEditorData;
	assert( pEditorData );
	if ( !pEditorData ) return FALSE;
	uSizeStuffObj = pEditorData->GetStuffObjCount();
	if ( 0 == uSizeStuffObj ) return FALSE;
	pStuffObj = pEditorData->GetStuffObj( 0 );
	assert( pStuffObj );
	if ( !pStuffObj ) return FALSE;
	uStuffObjId = pStuffObj->GetId();
	return TRUE;
}