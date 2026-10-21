#include "stdafx.h"
#include "CmdDeleteStuffObj.h"
#include "CaretObjStone.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorCaretEngine.h"
#include <assert.h>
#include "tchar.h"

CCmdDeleteStuffObj::CCmdDeleteStuffObj( HMEditorRoot* pEditorRoot, unsigned int uStuffObjIndex, ENUMOPERATIONTYPE eOpType )
: m_pEditorRoot( pEditorRoot )
, m_uStuffObjIndex( uStuffObjIndex )
, m_pStuffObj( NULL )
, m_bExecute( FALSE )
, m_eOpType( eOpType ) {

}

CCmdDeleteStuffObj::~CCmdDeleteStuffObj() {
	if ( m_bExecute ) {
		if ( m_pStuffObj )
			delete m_pStuffObj;
		m_pStuffObj = NULL;
	}
}

BOOL CCmdDeleteStuffObj::Execute() {
	if ( !m_pEditorRoot ) return FALSE;
	if ( m_bExecute ) return TRUE;
	HMEditorData* pEditorData = NULL;
	BOOL bRes = FALSE;
	StuffObjBase* pStuffObjTmp = NULL;

	pEditorData = m_pEditorRoot->m_pEditorData;
	if ( !pEditorData ) return FALSE;
	bRes = pEditorData->EraseStuffObj( m_uStuffObjIndex, &pStuffObjTmp );
	if ( bRes ) {
		if ( m_pStuffObj ) {
			assert( m_pStuffObj == pStuffObjTmp );
		}
		m_pStuffObj = pStuffObjTmp;
	}

	m_bExecute = bRes;
	return bRes;
}

BOOL CCmdDeleteStuffObj::Rollback() {
	if ( !m_pEditorRoot || !m_pStuffObj ) return FALSE;
	if ( !m_bExecute ) return TRUE;
	HMEditorData* pEditorData = NULL;
	BOOL bRes = FALSE;
	CaretObjBase* pNewCaretObj = NULL;
	
	pEditorData = m_pEditorRoot->m_pEditorData;
	if ( !pEditorData ) return FALSE;
	bRes = pEditorData->InsertStuffObj( m_uStuffObjIndex, m_pStuffObj );

	// set caret position.
	switch ( m_eOpType )
	{
	case EOPTYPE_BACK:
		{
			unsigned int uSSLInfoCount;
			StuffSegmentLocationInfo* pSSLInfo = NULL;
			unsigned int xPosHitInCanvas;

			uSSLInfoCount = m_pStuffObj->GetSSLInfoCount();
			assert( uSSLInfoCount > 0 );
			if ( uSSLInfoCount == 0 )
				return FALSE;
			pSSLInfo = m_pStuffObj->GetSSLInfo( uSSLInfoCount - 1 );
			assert( pSSLInfo );
			if ( !pSSLInfo )
				return FALSE;
			xPosHitInCanvas = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
			pNewCaretObj = m_pStuffObj->CreateCaretObj( pSSLInfo->m_uLineIndex, xPosHitInCanvas, m_pEditorRoot );
			if ( !pNewCaretObj ) {
				pNewCaretObj = new CaretObjStone( m_pEditorRoot, xPosHitInCanvas, m_pStuffObj->GetId(), CaretObjStone::ESIDETYPE_BACKWORD );
			} 
			assert( pNewCaretObj );
			m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );
		}
		break;
	case EOPTYPE_DELETE:
		{
			unsigned int uSSLInfoCount;
			StuffSegmentLocationInfo* pSSLInfo = NULL;
			unsigned int xPosHitInCanvas;

			uSSLInfoCount = m_pStuffObj->GetSSLInfoCount();
			assert( uSSLInfoCount > 0 );
			if ( uSSLInfoCount == 0 )
				return FALSE;
			pSSLInfo = m_pStuffObj->GetSSLInfo( 0 );
			assert( pSSLInfo );
			if ( !pSSLInfo )
				return FALSE;
			xPosHitInCanvas = pSSLInfo->m_uPosStart;
			pNewCaretObj = m_pStuffObj->CreateCaretObj( pSSLInfo->m_uLineIndex, xPosHitInCanvas, m_pEditorRoot );
			if ( !pNewCaretObj ) {
				pNewCaretObj = new CaretObjStone( m_pEditorRoot, xPosHitInCanvas, m_pStuffObj->GetId(), CaretObjStone::ESIDETYPE_FORWARD );
			} 
			assert( pNewCaretObj );
			m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );
		}
		break;
	default:
		assert( FALSE );
		break;
	}
	
	m_bExecute = !bRes;
	return bRes;
}
