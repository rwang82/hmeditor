#include "stdafx.h"
#include "CmdInsertTxtDataToTxtSeg.h"
#include "StuffObjTxtSeg.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "CaretObjTxtSeg.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorPickEngine.h"
#include "HMEditorDrawStuffObjTrigger.h"
#include <assert.h>

CCmdInsertTxtDataToTxtSeg::CCmdInsertTxtDataToTxtSeg( HMEditorRoot* pEditorRoot, unsigned int uStuffObjId, unsigned int uPoxCharIndex, const string_type& strData )
: m_pEditorRoot( pEditorRoot )
, m_uStuffObjId( uStuffObjId )
, m_uPosCharIndex( uPoxCharIndex )
, m_strData( strData )
, m_bExecute( FALSE ) {

}

CCmdInsertTxtDataToTxtSeg::~CCmdInsertTxtDataToTxtSeg() {}

BOOL CCmdInsertTxtDataToTxtSeg::Execute() {
	::OutputDebugString( _T("Enter CCmdInsertTxtDataToTxtSeg::Execute\n") );
	if ( m_bExecute ) return TRUE;
	StuffObjBase* pStuffObjTmp = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	CaretObjTxtSeg* pNewCaretObj = NULL;
	unsigned int uXPosHitTest;
	unsigned int uCLIndexCharLeft;

	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();
	//
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObjTmp ) )
		return FALSE;
	assert( pStuffObjTmp );
	if ( !pStuffObjTmp ) return FALSE;
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObjTmp;
	
	if ( !pStuffObjTxtSeg->_InsertString( m_uPosCharIndex, m_strData ) )
		return FALSE;
	pStuffObjTxtSeg->_UpdateAllCharWidth( m_pEditorRoot->m_pEditorView->GetCanvas() );

	// calc position
	m_pEditorRoot->m_pEditorLayoutEngine->ReCalcStuffObjPosition( m_uStuffObjId );
	// draw
	m_pEditorRoot->m_pEditorDrawStuffObjTrigger->DrawBackwardStuffObj( m_uStuffObjId );
	// set new caret object.
	if ( !pStuffObjTxtSeg->GetCharLeftPos( m_uPosCharIndex + m_strData.length(), uXPosHitTest, uCLIndexCharLeft ) ) {
		assert( FALSE );
		return FALSE;
	}
	pNewCaretObj = new CaretObjTxtSeg( m_pEditorRoot, uXPosHitTest, m_uStuffObjId, m_uPosCharIndex + m_strData.length(), uCLIndexCharLeft );
	m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );
	
	m_bExecute = TRUE;
	return TRUE;
}

BOOL CCmdInsertTxtDataToTxtSeg::Rollback() {
	if ( !m_bExecute ) return TRUE;
	StuffObjBase* pStuffObjTmp = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	CaretObjTxtSeg* pNewCaretObj = NULL;
	string_type strDataErased;
	unsigned int uXPosHitTest;
	unsigned int uCLIndexCharLeft = 0;

	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObjTmp ) )
		return FALSE;
	assert( pStuffObjTmp );
	if ( !pStuffObjTmp ) return FALSE;
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObjTmp;

	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();
	//
	if ( !pStuffObjTxtSeg->_EraseChar( m_uPosCharIndex, m_strData.length(), strDataErased ) )
		return FALSE;
	assert( _tcscmp( strDataErased.c_str(), m_strData.c_str() ) == 0 );
	pStuffObjTxtSeg->_UpdateAllCharWidth( m_pEditorRoot->m_pEditorView->GetCanvas() );

	// set new caret object.
	if ( !pStuffObjTxtSeg->GetCharLeftPos( m_uPosCharIndex, uXPosHitTest, uCLIndexCharLeft ) ) {
		assert( FALSE );
		return FALSE;
	}
	pNewCaretObj = new CaretObjTxtSeg( m_pEditorRoot, uXPosHitTest, m_uStuffObjId, m_uPosCharIndex, uCLIndexCharLeft );
	m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );
	
	// calc position
	m_pEditorRoot->m_pEditorLayoutEngine->ReCalcStuffObjPosition( m_uStuffObjId );
	// draw
	m_pEditorRoot->m_pEditorDrawStuffObjTrigger->DrawBackwardStuffObj( m_uStuffObjId );
	
	m_bExecute = FALSE;
	return TRUE;
}
