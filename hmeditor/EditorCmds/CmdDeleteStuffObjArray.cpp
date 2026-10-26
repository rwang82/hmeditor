#include "stdafx.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorPickEngine.h"
#include "CmdDeleteStuffObjArray.h"
#include "MemFuncPack.h"
#include <assert.h>
//
#define CMDDELSTUFFOBJARRAY_FLAG_NONE (0x00000000)
#define CMDDELSTUFFOBJARRAY_FLAG_STUFFOBJSAREHERE (0x00000001)
#define CMDDELSTUFFOBJARRAY_FLAG_EXECUTE (0x00000002)
//
static BOOL GetStuffObjIds( HMEditorData::stuffobj_container_type& containerStuffObj, HMEditorData::stuffobjid_container_type& containerStuffObjId );
static BOOL IsEqual( HMEditorData::stuffobj_container_type& containerStuffObjLHV, HMEditorData::stuffobj_container_type& containerStuffObjRHV );
//
CCmdDeleteStuffObjArray::CCmdDeleteStuffObjArray( HMEditorRoot* pEditorRoot, unsigned int uStuffObjIndex, unsigned int uStuffObjCount )
: m_pEditorRoot( pEditorRoot )
, m_uStuffObjIndex( uStuffObjIndex )
, m_uFlag( CMDDELSTUFFOBJARRAY_FLAG_NONE ) {
	if ( !m_pEditorRoot ) {
		assert( FALSE );
		return;
	}
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjs( uStuffObjIndex, uStuffObjCount, m_containerStuffObj ) ) {
		assert( FALSE );
		return;
	}
	//
	m_uFlag |= CMDDELSTUFFOBJARRAY_FLAG_STUFFOBJSAREHERE;
}
//
CCmdDeleteStuffObjArray::~CCmdDeleteStuffObjArray() {
	if ( m_uFlag & CMDDELSTUFFOBJARRAY_FLAG_EXECUTE ) {
		_ClearStuffObjs();
	} else {
		
	}
}
//
void CCmdDeleteStuffObjArray::_ClearStuffObjs() {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObjTmp = NULL;

	iendStuffObj = m_containerStuffObj.end();
	for ( itStuffObj = m_containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObjTmp = *itStuffObj;
		delete pStuffObjTmp;
		pStuffObjTmp = NULL;
	}
	m_containerStuffObj.clear();
}
//
BOOL CCmdDeleteStuffObjArray::Execute() {
	if ( !m_pEditorRoot || !_IsStuffObjsHere() ) return FALSE;
	if ( m_uFlag & CMDDELSTUFFOBJARRAY_FLAG_EXECUTE ) return TRUE;
	HMEditorData::stuffobjid_container_type containerStuffObjId;
	HMEditorData::stuffobj_container_type containerStuffObjTmp;

	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();
	
	//
	if ( !GetStuffObjIds( m_containerStuffObj, containerStuffObjId ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !m_pEditorRoot->m_pEditorData->EraseStuffObjs( containerStuffObjId, containerStuffObjTmp ) ) {
		assert( FALSE );
		return FALSE;
	}
	assert( IsEqual( containerStuffObjTmp, m_containerStuffObj ) );
	
	m_uFlag |= CMDDELSTUFFOBJARRAY_FLAG_EXECUTE;
	return TRUE;
}
//
BOOL CCmdDeleteStuffObjArray::Rollback() {
	if ( !m_pEditorRoot || !_IsStuffObjsHere() ) return FALSE;
	if ( !( m_uFlag & CMDDELSTUFFOBJARRAY_FLAG_EXECUTE ) ) return TRUE;

	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();
	//
	if ( !m_pEditorRoot->m_pEditorData->InsertStuffObjs( m_uStuffObjIndex, m_containerStuffObj ) ) {
		assert( FALSE );
		return FALSE;
	}

	m_uFlag &= ~CMDDELSTUFFOBJARRAY_FLAG_EXECUTE;
	return TRUE;
}
//
BOOL CCmdDeleteStuffObjArray::_IsStuffObjsHere() {
	return ( m_uFlag & CMDDELSTUFFOBJARRAY_FLAG_STUFFOBJSAREHERE );
}
//
BOOL GetStuffObjIds( HMEditorData::stuffobj_container_type& containerStuffObj, HMEditorData::stuffobjid_container_type& containerStuffObjId ) {
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObjTmp = NULL;

	containerStuffObjId.clear();
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObjTmp = *itStuffObj;
		containerStuffObjId.push_back( pStuffObjTmp->GetId() );
	}
	return TRUE;
}
//
BOOL IsEqual( HMEditorData::stuffobj_container_type& containerStuffObjLHV, HMEditorData::stuffobj_container_type& containerStuffObjRHV ) {
	if ( containerStuffObjLHV.size() != containerStuffObjRHV.size() )
		return FALSE;
	unsigned int uStuffObjCount;
	StuffObjBase* pStuffObjLHV = NULL;
	StuffObjBase* pStuffObjRHV = NULL;
	
	uStuffObjCount = containerStuffObjLHV.size();
	for ( unsigned int uIndex = 0; uIndex<uStuffObjCount; ++uIndex ) {
		pStuffObjLHV = containerStuffObjLHV[ uIndex ];
		pStuffObjRHV = containerStuffObjRHV[ uIndex ];
		if ( pStuffObjLHV != pStuffObjRHV )
			return FALSE;
	}

	return TRUE;
}


