#include "stdafx.h"
#include "HMEditorDataExportBase.h"
#include "PositionObj.h"
#include <assert.h>

HMEditorDataExportBase::HMEditorDataExportBase( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot )
: m_pPosObjForward( NULL )
, m_pPosObjBackward( NULL )
, m_pEditorRoot( pEditorRoot ) {
	if ( !pPosObjBegin || !pPosObjEnd || !m_pEditorRoot )
		return;

	if ( pPosObjBegin->IsLessEqual( pPosObjEnd, m_pEditorRoot ) ) {
		m_pPosObjForward = pPosObjBegin->Clone();
		m_pPosObjBackward = pPosObjEnd->Clone();
	} else {
		m_pPosObjForward = pPosObjEnd->Clone();
		m_pPosObjBackward = pPosObjBegin->Clone();
	}
}

HMEditorDataExportBase::~HMEditorDataExportBase() {
	if ( m_pPosObjForward )
		delete m_pPosObjForward;
	m_pPosObjForward = NULL;
	
	if ( m_pPosObjBackward )
		delete m_pPosObjBackward;
	m_pPosObjBackward = NULL;
}

BOOL HMEditorDataExportBase::_IsPosObjAvailable() const { 
	if ( !m_pPosObjForward || !m_pPosObjBackward || !m_pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !m_pPosObjForward->IsLessEqual( m_pPosObjBackward, m_pEditorRoot ) )
		return FALSE;

	return TRUE; 
};


