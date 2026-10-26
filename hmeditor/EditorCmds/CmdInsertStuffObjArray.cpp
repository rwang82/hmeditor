#include "stdafx.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "CmdInsertStuffObjArray.h"
#include <assert.h>

//
static void FillStuffObjArrayToContainer( StuffObjBase* const aryStuffObj[], unsigned int uStuffObjCount, HMEditorData::stuffobj_container_type& containerStuffObj );
static void GetStuffObjId( const HMEditorData::stuffobj_container_type& containerStuffObj, HMEditorData::stuffobjid_container_type& containerStuffObjId );
static BOOL IsEqual( HMEditorData::stuffobj_container_type& containerStuffObjLHV, HMEditorData::stuffobj_container_type& containerStuffObjRHV );
//
CCmdInsertStuffObjArray::CCmdInsertStuffObjArray( HMEditorRoot* pEditorRoot, unsigned int uStuffObjIndex, StuffObjBase* const aryStuffObj[], unsigned int uStuffObjCount ) 
: m_pEditorRoot( pEditorRoot )
, m_uStuffObjIndex( uStuffObjIndex )
, m_bExecute( FALSE )
{
	FillStuffObjArrayToContainer( aryStuffObj, uStuffObjCount, m_containerStuffObj );
}

CCmdInsertStuffObjArray::~CCmdInsertStuffObjArray() {
	if ( !m_bExecute ) {
		_ClearAllInsertStuffObj();
	}
}

BOOL CCmdInsertStuffObjArray::Execute() {
	if ( !m_pEditorRoot || ( m_containerStuffObj.size() == 0 ) ) return FALSE;
	if ( m_bExecute ) return TRUE;
	BOOL bRes = FALSE;
	
	if ( !m_pEditorRoot->m_pEditorData->InsertStuffObjs( m_uStuffObjIndex, m_containerStuffObj ) )
		return FALSE;
	//
	m_bExecute = TRUE;
	return TRUE;
}

BOOL CCmdInsertStuffObjArray::Rollback() {
	if ( !m_pEditorRoot || ( m_containerStuffObj.size() == 0 ) ) return FALSE;
	if ( !m_bExecute ) return TRUE;
	BOOL bRes = FALSE;
	HMEditorData::stuffobjid_container_type containerStuffObjId;
	HMEditorData::stuffobj_container_type containerStuffObjTmp;

	GetStuffObjId( m_containerStuffObj, containerStuffObjId );
	bRes = m_pEditorRoot->m_pEditorData->EraseStuffObjs( containerStuffObjId, containerStuffObjTmp );
	if ( !bRes )
		return FALSE;
	assert( IsEqual( m_containerStuffObj, containerStuffObjTmp ) );
	
	m_bExecute = FALSE;
	return TRUE;
}

void CCmdInsertStuffObjArray::_ClearAllInsertStuffObj() {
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

void GetStuffObjId( const HMEditorData::stuffobj_container_type& containerStuffObj, HMEditorData::stuffobjid_container_type& containerStuffObjId ) {
	HMEditorData::stuffobj_container_type::const_iterator citStuffObj, ciendStuffObj;
	const StuffObjBase* pStuffObj = NULL;
	
	containerStuffObjId.clear();
	ciendStuffObj = containerStuffObj.end();
	for ( citStuffObj = containerStuffObj.begin(); citStuffObj!=ciendStuffObj; ++citStuffObj ) {
		pStuffObj = *citStuffObj;
		containerStuffObjId.push_back( pStuffObj->GetId() );
	}
}

BOOL IsEqual( HMEditorData::stuffobj_container_type& containerStuffObjLHV, HMEditorData::stuffobj_container_type& containerStuffObjRHV ) {
	if ( containerStuffObjLHV.size() != containerStuffObjRHV.size() )
		return FALSE;
	StuffObjBase* pStuffObjLHV = NULL;
	StuffObjBase* pStuffObjRHV = NULL;
	unsigned int uStuffObjCount;

	uStuffObjCount = containerStuffObjLHV.size();
	for ( unsigned int uStuffObjIndex = 0; uStuffObjIndex<uStuffObjCount; ++uStuffObjIndex ) {
		pStuffObjLHV = containerStuffObjLHV[ uStuffObjIndex ];
		pStuffObjRHV = containerStuffObjRHV[ uStuffObjIndex ];
		if ( pStuffObjLHV != pStuffObjRHV )
			return FALSE;
	}
	return TRUE;
}

void FillStuffObjArrayToContainer( StuffObjBase* const aryStuffObj[], unsigned int uStuffObjCount, HMEditorData::stuffobj_container_type& containerStuffObj ) {
	if ( !aryStuffObj || uStuffObjCount == 0 )
		return;
	containerStuffObj.clear();
	for ( unsigned int uIndex = 0; uIndex<uStuffObjCount; ++uIndex ) {
		containerStuffObj.push_back( aryStuffObj[ uIndex ] );
	}
}