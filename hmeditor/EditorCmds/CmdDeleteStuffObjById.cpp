#include "stdafx.h"
#include "CmdDeleteStuffObjById.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorPickEngine.h"
#include <assert.h>
//
#define CMDDELSTUFFOBJBYID_FLAG_NONE (0x00000000)
#define CMDDELSTUFFOBJBYID_FLAG_EXECUTE (0x00000001)
//
CCmdDeleteStuffObjById::CCmdDeleteStuffObjById( HMEditorRoot* pEditorRoot, const stuffobjid_container_type& containerStuffObjIdNeedDel )
: m_uFlag( CMDDELSTUFFOBJBYID_FLAG_NONE )
, m_pEditorRoot( pEditorRoot )
, m_containerStuffObjIdNeedDel( containerStuffObjIdNeedDel )
, m_uStuffObjIndex1st( 0 ) {
	assert( m_pEditorRoot );
}

CCmdDeleteStuffObjById::~CCmdDeleteStuffObjById() {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObjTmp = NULL;

	// the executed command owns the objects it took out of the document
	// (EraseStuffObjs hands them over): eviction, ClearCmdCache and the
	// controller teardown all destruct it in that state, so they die here.
	// after a Rollback the objects are back in the document and live there.
	if ( !( m_uFlag & CMDDELSTUFFOBJBYID_FLAG_EXECUTE ) )
		return;
	iendStuffObj = m_containerStuffObjDel.end();
	for ( itStuffObj = m_containerStuffObjDel.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObjTmp = (*itStuffObj);
		delete pStuffObjTmp;
		pStuffObjTmp = NULL;
	}
	m_containerStuffObjDel.clear();
}

BOOL CCmdDeleteStuffObjById::Execute() {
	if ( !m_pEditorRoot )
		return FALSE;
	if ( ( m_uFlag & CMDDELSTUFFOBJBYID_FLAG_EXECUTE )
		|| ( m_containerStuffObjIdNeedDel.size() == 0 ) )
		return TRUE;
	assert( m_containerStuffObjDel.size() == 0 );
	
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();

	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( m_containerStuffObjIdNeedDel, m_containerStuffObjDel ) ) {
		m_containerStuffObjDel.clear();
		return FALSE;
	}

	if ( !m_pEditorRoot->m_pEditorData->Get1stStuffObjIndex( m_containerStuffObjIdNeedDel, m_uStuffObjIndex1st ) ) {
		assert( FALSE );
		m_containerStuffObjDel.clear();
		return FALSE;
	}

	if ( !m_pEditorRoot->m_pEditorData->EraseStuffObjs( m_containerStuffObjIdNeedDel, m_containerStuffObjDel ) ) {
		assert( FALSE );
		m_containerStuffObjDel.clear();
		return FALSE;
	}

	m_uFlag |= CMDDELSTUFFOBJBYID_FLAG_EXECUTE;
	return TRUE;
}

BOOL CCmdDeleteStuffObjById::Rollback() {
	if ( !m_pEditorRoot )
		return FALSE;
	if ( !( m_uFlag & CMDDELSTUFFOBJBYID_FLAG_EXECUTE ) 
		|| ( m_containerStuffObjIdNeedDel.size() == 0 ) )
		return TRUE;
	assert( m_containerStuffObjDel.size() != 0 );
	
	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();
	//
	if ( !m_pEditorRoot->m_pEditorData->InsertStuffObjs( m_uStuffObjIndex1st, m_containerStuffObjDel ) ) {
		assert( FALSE );
		return FALSE;
	}

	m_containerStuffObjDel.clear();
	m_uFlag &= ~CMDDELSTUFFOBJBYID_FLAG_EXECUTE;
	return TRUE;
	
}