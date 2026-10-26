#include "stdafx.h"
#include "CmdDeleteTxtDataInTxtSeg.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorDrawStuffObjTrigger.h"
#include "HMEditorCaretEngine.h"
#include "StuffObjTxtSeg.h"
#include "CaretObjTxtSeg.h"
#include <assert.h>

CCmdDeleteTxtDataInTxtSeg::CCmdDeleteTxtDataInTxtSeg( HMEditorRoot* pEditorRoot, unsigned int uStuffObjId, unsigned int uPoxCharIndex, unsigned int uDelCharCount, ENUMOPERATIONTYPE eOpType )
: m_pEditorRoot( pEditorRoot )
, m_uStuffObjId( uStuffObjId )
, m_uPosCharIndex( uPoxCharIndex )
, m_uDelCharCount( uDelCharCount )
, m_strTxtData( _T("") )
, m_bExecute( FALSE )
, m_eOpType( eOpType ) {
}

CCmdDeleteTxtDataInTxtSeg::~CCmdDeleteTxtDataInTxtSeg() {
}

BOOL CCmdDeleteTxtDataInTxtSeg::Execute() {
	if ( m_bExecute ) return TRUE;
	StuffObjBase* pStuffObjTmp = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	CaretObjTxtSeg* pNewCaretObj = NULL;
	string_type strDataErased;
	unsigned int uCharCount;
	unsigned int uXPosHitTest = 0;
	unsigned int uCLIndexCharLeft = 0;

	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObjTmp ) )
		return FALSE;
	assert( pStuffObjTmp );
	if ( !pStuffObjTmp ) return FALSE;
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObjTmp;
	//
	uCharCount = pStuffObjTxtSeg->GetTxtData().length();
	assert( m_uPosCharIndex + m_uDelCharCount <= uCharCount );
	if ( m_uPosCharIndex + m_uDelCharCount > uCharCount )
		return FALSE;
	if ( !pStuffObjTxtSeg->_EraseChar( m_uPosCharIndex, m_uDelCharCount, strDataErased ) )
		return FALSE;
	assert( strDataErased.length() == m_uDelCharCount );
	m_strTxtData = strDataErased;
	//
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

	m_bExecute = TRUE;
	return TRUE;
}

BOOL CCmdDeleteTxtDataInTxtSeg::Rollback() {
	if ( !m_bExecute ) return TRUE;
	StuffObjBase* pStuffObjTmp = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	CaretObjTxtSeg* pNewCaretObj = NULL;
	unsigned int uCharCount;
	unsigned int uXPosHitTest;
	unsigned int uCLIndexCharLeft = 0;
	
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObjTmp ) )
		return FALSE;
	assert( pStuffObjTmp );
	if ( !pStuffObjTmp ) return FALSE;
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObjTmp;
	//
	assert( m_uDelCharCount == m_strTxtData.length() );
	if ( m_uDelCharCount != m_strTxtData.length() ) 
		return FALSE;
	uCharCount = pStuffObjTxtSeg->GetTxtData().length();
	assert( m_uPosCharIndex <= uCharCount );
	if ( m_uPosCharIndex > uCharCount )
		return FALSE;
	if ( !pStuffObjTxtSeg->_InsertString( m_uPosCharIndex, m_strTxtData ) )
		return FALSE;
	m_strTxtData = _T("");
	
	//	
	pStuffObjTxtSeg->_UpdateAllCharWidth( m_pEditorRoot->m_pEditorView->GetCanvas() );

	// calc position
	m_pEditorRoot->m_pEditorLayoutEngine->ReCalcStuffObjPosition( m_uStuffObjId );
	// draw
	m_pEditorRoot->m_pEditorDrawStuffObjTrigger->DrawBackwardStuffObj( m_uStuffObjId );
	// set new caret object.
	if ( !pStuffObjTxtSeg->GetCharLeftPos( m_uPosCharIndex + m_uDelCharCount, uXPosHitTest, uCLIndexCharLeft ) ) {
		assert( FALSE );
		return FALSE;
	}
	pNewCaretObj = new CaretObjTxtSeg( m_pEditorRoot, uXPosHitTest, m_uStuffObjId, ( m_eOpType == EOPTYPE_BACK ) ? ( m_uPosCharIndex + m_uDelCharCount ) : m_uPosCharIndex, uCLIndexCharLeft );
	m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );
	
	m_bExecute = FALSE;
	return TRUE;
}