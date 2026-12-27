#include "stdafx.h"
#include "HMEditorData.h"
#include "StuffObjBase.h"
#include "StuffObjPicGdiplus.h"
#include "StuffObjPicGif.h"
#include "HMEditorEventDefs.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include <assert.h>

HMEditorData::HMEditorData() {}

HMEditorData::~HMEditorData() {
	_DeleteAllStuffObj();
}

// The built-in picture ids belong to the built-in picture classes (a host's
// own object types carry their own GetType ids, API doc section 7), so the
// type switch plus static_cast is exact. A picture whose file did not load
// used to reach the layout engine, which sized it from an unloaded image:
// 0xC0000005 in Release, an assert in Debug. Now it is refused on the way in.
BOOL HMEditorData::IsStuffObjInsertable( const StuffObjBase* pStuffObj ) {
	if ( !pStuffObj )
		return FALSE;
	switch ( pStuffObj->GetType() ) {
	case STUFFOBJTYPE_PICGDIPLUS:
		if ( static_cast< const CStuffObjPicGdiplus* >( pStuffObj )->IsValid() )
			return TRUE;
		break;
	case STUFFOBJTYPE_PICGIF:
		if ( static_cast< const CStuffObjPicGif* >( pStuffObj )->IsValid() )
			return TRUE;
		break;
	default:
		return TRUE;
	}
	// one log line for every caller (data layer, commands, JSON import)
	::OutputDebugString( _T("HMEditor: insert refused - the picture did not load\n") );
	return FALSE;
}

unsigned int HMEditorData::GetStuffObjCount() {
	return m_containerStuffObjs.size();
}

StuffObjBase* HMEditorData::GetStuffObj( unsigned int uIndex ) {
	if ( uIndex >= m_containerStuffObjs.size() ) return NULL;
	return m_containerStuffObjs[uIndex];
}

BOOL HMEditorData::GetStuffObjId( unsigned int uIndexBegin, unsigned int uIndexEnd, stuffobjid_container_type& containerStuffObjId ) {
	if ( uIndexBegin > uIndexEnd ) return FALSE;
	unsigned int uStuffObjCount;
	unsigned int uStuffObjIndex;
	StuffObjBase* pStuffObj = NULL;

	uStuffObjCount = m_containerStuffObjs.size();
	containerStuffObjId.clear();
	//
	if ( uStuffObjCount == 0 ) {
		return TRUE;
	}
	if ( uIndexBegin >= uStuffObjCount ) {
		return TRUE;
	}
	if ( uIndexEnd >= uStuffObjCount ) {
		uIndexEnd = uStuffObjCount - 1;
	}
	//
	for ( uStuffObjIndex = uIndexBegin; uStuffObjIndex<=uIndexEnd; ++uStuffObjIndex ) {
		pStuffObj = m_containerStuffObjs[ uStuffObjIndex ];
		assert( pStuffObj );
		containerStuffObjId.push_back( pStuffObj->GetId() );
	}
	
	return TRUE;
}

BOOL HMEditorData::_InsertStuffObj( unsigned int uIndex, StuffObjBase* pStuffObj ) {
	if ( !pStuffObj ) return FALSE;
	if ( uIndex > m_containerStuffObjs.size() ) return FALSE;
	if ( _HasStuffObj( pStuffObj ) ) return FALSE;
	if ( !IsStuffObjInsertable( pStuffObj ) ) return FALSE;   // runtime condition, no assert

	m_containerStuffObjs.insert( m_containerStuffObjs.begin() + uIndex, pStuffObj );
	return TRUE;
}

BOOL HMEditorData::_EraseStuffObjs( const stuffobjid_container_type& containerStuffObjId, stuffobj_container_type& containerStuffObj ) {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	stuffobjid_container_type::const_iterator citStuffObjId, ciendStuffObjId;
	StuffObjBase* pStuffObj = NULL;

	CMemFuncPack mfpkClearContainerStuffObjPopup( &containerStuffObj, &stuffobj_container_type::clear );
	// collect stuff objects which need pop up.
	containerStuffObj.clear();
	ciendStuffObjId = containerStuffObjId.end();
	for ( citStuffObjId = containerStuffObjId.begin(); citStuffObjId!=ciendStuffObjId; ++citStuffObjId ) {
		iendStuffObj = m_containerStuffObjs.end();
		for ( itStuffObj = m_containerStuffObjs.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
			pStuffObj = (*itStuffObj);
			if ( pStuffObj->GetId() == *citStuffObjId ) {
				containerStuffObj.push_back( pStuffObj );
				break;
			}
		}
		if ( itStuffObj == iendStuffObj ) { // not match *citStuffObjId.
			assert( FALSE );
			return FALSE;
		}
	}
	// erase stuff object from m_containerStuffObjs
	ciendStuffObjId = containerStuffObjId.end();
	for ( citStuffObjId = containerStuffObjId.begin(); citStuffObjId!=ciendStuffObjId; ++citStuffObjId ) {
		iendStuffObj = m_containerStuffObjs.end();
		for ( itStuffObj = m_containerStuffObjs.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
			pStuffObj = (*itStuffObj);
			if ( pStuffObj->GetId() == *citStuffObjId ) {
				m_containerStuffObjs.erase( itStuffObj );
				break;
			}
		}
	}
	
	mfpkClearContainerStuffObjPopup.Cancel();
	return TRUE;
}

BOOL HMEditorData::_EraseStuffObj( unsigned int uIndex, StuffObjBase** ppStuffObj ) {
	if ( uIndex >= m_containerStuffObjs.size() ) return FALSE;
	StuffObjBase* pStuffObjTmp = NULL;

	pStuffObjTmp = m_containerStuffObjs[ uIndex ];
	if ( ppStuffObj )
		*ppStuffObj = pStuffObjTmp;
	m_containerStuffObjs.erase( m_containerStuffObjs.begin() + uIndex );
	return TRUE;
}

BOOL HMEditorData::InsertStuffObj( unsigned int uIndex, StuffObjBase* pStuffObj ) {
	BOOL bRes = FALSE;

	bRes = _InsertStuffObj( uIndex, pStuffObj );
	
	if ( bRes )
		Notify( HMEDITORDATA_EVENT_INSERT_STUFFOBJ, (LPARAM)pStuffObj, (LPARAM)uIndex );

	return bRes;
}

BOOL HMEditorData::InsertStuffObjs( unsigned int uIndex, stuffobj_container_type& containerStuffObj ) {
	if ( containerStuffObj.size() == 0 )
		return TRUE;
	unsigned int uStuffObjCount;
	StuffObjBase* pStuffObj = NULL;

	uStuffObjCount = m_containerStuffObjs.size();
	if ( uIndex > uStuffObjCount ) {
		assert( FALSE );
		return FALSE;
	}

	// validate like the single-object path: reject NULL elements and objects
	// already held by the document - fail before touching the container.
	stuffobj_container_type::const_iterator citStuffObj, ciendStuffObj;
	ciendStuffObj = containerStuffObj.end();
	for ( citStuffObj = containerStuffObj.begin(); citStuffObj!=ciendStuffObj; ++citStuffObj ) {
		pStuffObj = (*citStuffObj);
		if ( !pStuffObj || _HasStuffObj( pStuffObj ) ) {
			assert( FALSE );
			return FALSE;
		}
		// a picture that did not load is a runtime condition, not a programmer
		// error: the whole batch is refused, without an assert
		if ( !IsStuffObjInsertable( pStuffObj ) )
			return FALSE;
	}

	m_containerStuffObjs.insert(m_containerStuffObjs.begin() + uIndex, containerStuffObj.begin(), containerStuffObj.end());

	

	Notify( HMEDITORDATA_EVENT_INSERT_STUFFOBJS, (LPARAM)(&containerStuffObj), (LPARAM)uIndex );

	return TRUE;
}

BOOL HMEditorData::EraseStuffObj( unsigned int uIndex, StuffObjBase** ppStuffObj ) {
	if ( uIndex >= m_containerStuffObjs.size() ) return FALSE;
	StuffObjBase* pStuffObjTmp = NULL;
	
	//
	pStuffObjTmp = m_containerStuffObjs[ uIndex ];
	Notify( HMEDITORDATA_EVENT_ERASING_STUFFOBJ, (LPARAM)pStuffObjTmp, (LPARAM)uIndex );
	
	//
	return _EraseStuffObj( uIndex, ppStuffObj );
}


BOOL HMEditorData::EraseStuffObjs( const stuffobjid_container_type& containerStuffObjId, stuffobj_container_type& containerStuffObj ) {
	Notify( HMEDITORDATA_EVENT_ERASING_STUFFOBJS, (LPARAM)(&containerStuffObjId) );

	return _EraseStuffObjs( containerStuffObjId, containerStuffObj );
}

void HMEditorData::DeleteAllStuffObj() {
	// runtime-safe clear: fire ERASING events (observers evacuate cleanly),
	// then delete the detached objects. The teardown path keeps using
	// _DeleteAllStuffObj directly (observers already severed there).
	if ( m_containerStuffObjs.size() == 0 )
		return;
	stuffobjid_container_type containerStuffObjId;
	stuffobj_container_type containerStuffObjPopped;
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;

	if ( !GetStuffObjId( 0, m_containerStuffObjs.size() - 1, containerStuffObjId ) )
		return;
	if ( !EraseStuffObjs( containerStuffObjId, containerStuffObjPopped ) )
		return;
	iendStuffObj = containerStuffObjPopped.end();
	for ( itStuffObj = containerStuffObjPopped.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		if ( (*itStuffObj) )
			delete (*itStuffObj);
	}
}

void HMEditorData::_DeleteAllStuffObj() {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj = NULL;

	iendStuffObj = m_containerStuffObjs.end();
	for ( itStuffObj = m_containerStuffObjs.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = *itStuffObj;
		if ( pStuffObj ) {
			delete pStuffObj;
			pStuffObj = NULL;
		}
	}
	m_containerStuffObjs.clear();
}

BOOL HMEditorData::_HasStuffObj( StuffObjBase* pStuffObj ) const {
	if ( !pStuffObj ) return FALSE;
	stuffobj_container_type::const_iterator c_itStuffObj, c_iendStuffObj;

	c_iendStuffObj = m_containerStuffObjs.end();
	for ( c_itStuffObj = m_containerStuffObjs.begin(); c_itStuffObj!=c_iendStuffObj; ++c_itStuffObj ) {
		if ( *c_itStuffObj == pStuffObj ) return TRUE;
	}
	
	return FALSE;
}


void HMEditorData::EnumAllStuffObj( fnStuffObjEnumProcType pfnEnumProc, void* pParam ) {
	stuffobj_container_type::const_iterator citStuffObj, ciendStuffObj;

	ciendStuffObj = m_containerStuffObjs.end();
	for ( citStuffObj = m_containerStuffObjs.begin(); citStuffObj!=ciendStuffObj; ++citStuffObj ) {
		if ( !pfnEnumProc( (*citStuffObj), pParam ) ) {
			break;
		}
	}
}

BOOL HMEditorData::GetStuffObjById( unsigned int uStuffObjId, StuffObjBase** ppStuffObj ) {
	if ( !ppStuffObj ) return FALSE;
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj;

	iendStuffObj = m_containerStuffObjs.end();
	for ( itStuffObj = m_containerStuffObjs.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = (*itStuffObj);
		if ( pStuffObj->GetId() == uStuffObjId ) {
			*ppStuffObj = pStuffObj;
			return TRUE;
		}
	}

	return FALSE;
}

BOOL HMEditorData::_GetStuffObjById( unsigned int uStuffObjId, StuffObjBase** ppStuffObj ) {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;

	iendStuffObj = m_containerStuffObjs.end();
	for ( itStuffObj = m_containerStuffObjs.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		if ( (*itStuffObj)->GetId() == uStuffObjId ) {
			*ppStuffObj = (*itStuffObj);
			return TRUE;
		}
	}
	return FALSE;
}

BOOL HMEditorData::GetStuffObjById( const stuffobjid_container_type& containerStuffObjId, stuffobj_container_type& containerStuffObj ) {
	return _GetStuffObjById( containerStuffObjId, containerStuffObj );
}

BOOL HMEditorData::_GetStuffObjById( const stuffobjid_container_type& containerStuffObjId, stuffobj_container_type& containerStuffObj ) {
	stuffobjid_container_type::const_iterator c_itStuffObjId, c_iendStuffObjId;
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj = NULL;

	containerStuffObj.clear();
	iendStuffObj = m_containerStuffObjs.end();
	for ( itStuffObj = m_containerStuffObjs.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = (*itStuffObj);
		c_iendStuffObjId = containerStuffObjId.end();
		for ( c_itStuffObjId = containerStuffObjId.begin(); c_itStuffObjId<c_iendStuffObjId; ++c_itStuffObjId ) {
			if ( pStuffObj->GetId() == (*c_itStuffObjId) ) {
				containerStuffObj.push_back( pStuffObj );
				break;
			}
		}
	}

	// check if match all stuff object to stuff object id.
	assert( containerStuffObj.size() <= containerStuffObjId.size() );
	if ( containerStuffObj.size() != containerStuffObjId.size() ) 
	{ // not match all, so failed.
		containerStuffObj.clear();
		return FALSE;
	}
	
	return TRUE;
}

BOOL HMEditorData::_GetStuffObjIndex( const StuffObjBase* pStuffObj, unsigned int& uStuffObjIndex ) const {
	if ( !pStuffObj )
		return FALSE;
	stuffobj_container_type::const_iterator c_itStuffObj, c_iendStuffObj;
	unsigned int uIndex;

	uIndex = 0;
	c_iendStuffObj = m_containerStuffObjs.end();
	for ( c_itStuffObj = m_containerStuffObjs.begin(); c_itStuffObj!=c_iendStuffObj; ++c_itStuffObj ) {
		if ( (*c_itStuffObj) == pStuffObj ) {
			uStuffObjIndex = uIndex;
			return TRUE;
		}
		++uIndex;
	}
	return FALSE;
}

BOOL HMEditorData::GetAllStuffObj( stuffobj_container_type& containerStuffObj ) {
	return _GetAllStuffObj( containerStuffObj );
}

BOOL HMEditorData::_GetAllStuffObj( stuffobj_container_type& containerStuffObj ) {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;	

	containerStuffObj.clear();
	iendStuffObj = m_containerStuffObjs.end();
	for ( itStuffObj = m_containerStuffObjs.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		containerStuffObj.push_back( *itStuffObj );
	}
	return TRUE;
}

BOOL HMEditorData::GetStuffObjs( unsigned int uStuffObjIndex, unsigned int uStuffObjCount, stuffobj_container_type& containerStuffObj ) {
	return _GetStuffObjs( uStuffObjIndex, uStuffObjCount, containerStuffObj );
}

BOOL HMEditorData::_GetStuffObjs( unsigned int uStuffObjIndex, unsigned int uStuffObjCount, stuffobj_container_type& containerStuffObj ) {
	unsigned int uStuffObjTotal; 

	uStuffObjTotal = m_containerStuffObjs.size();
	if ( uStuffObjIndex > uStuffObjTotal || uStuffObjCount > uStuffObjTotal - uStuffObjIndex ) {   // overflow-free bounds check
		assert( FALSE );
		return FALSE;
	}
	containerStuffObj.clear();
	for ( unsigned int uIndex = 0; uIndex<uStuffObjCount; ++uIndex ) {
		containerStuffObj.push_back( m_containerStuffObjs[ uStuffObjIndex + uIndex ] );
	}
	return TRUE;
}

BOOL HMEditorData::GetAllBackwardStuffObj( unsigned int idStuffObjEnd, stuffobj_container_type& containerStuffObj ) {
	return _GetAllBackwardStuffObj( idStuffObjEnd, containerStuffObj );
}

BOOL HMEditorData::_GetAllBackwardStuffObj( unsigned int idStuffObjEnd, stuffobj_container_type& containerStuffObj ) {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;	
	BOOL bFind = FALSE;

	bFind = FALSE;
	iendStuffObj = m_containerStuffObjs.end();
	for ( itStuffObj = m_containerStuffObjs.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		if ( bFind ) {
			containerStuffObj.push_back( *itStuffObj );
		} else {
			if ( (*itStuffObj)->GetId() == idStuffObjEnd ) {
				bFind = TRUE;
			}
		}
	}
	return bFind;
}

BOOL HMEditorData::GetStuffObjIndex( unsigned int idStuffObj, unsigned int& uStuffObjIndex ) const {
	return _GetStuffObjIndex( idStuffObj, uStuffObjIndex );
}

BOOL HMEditorData::Get1stStuffObjIndex( const stuffobjid_container_type& containerStuffObjId, unsigned int& u1stStuffObjIndex ) const {
	stuffobj_container_type::const_iterator citStuffObj, ciendStuffObj;
	stuffobjid_container_type::const_iterator citId, ciendId;

	ciendStuffObj = m_containerStuffObjs.end();
	for ( citStuffObj = m_containerStuffObjs.begin(); citStuffObj!=ciendStuffObj; ++citStuffObj ) {
		ciendId = containerStuffObjId.end();
		for ( citId = containerStuffObjId.begin(); citId!=ciendId; ++citId ) {
			if ( (*citStuffObj)->GetId() == (*citId) ) {
				u1stStuffObjIndex = ( citStuffObj - m_containerStuffObjs.begin() );
				return TRUE;
			}
		}
	}
	
	return FALSE;
}

BOOL HMEditorData::_GetStuffObjIndex( unsigned int idStuffObj, unsigned int& uStuffObjIndex ) const {
	stuffobj_container_type::const_iterator c_itStuffObj, c_iendStuffObj;
	unsigned int uIndex = 0;

	uIndex = 0;
	c_iendStuffObj = m_containerStuffObjs.end();
	for ( c_itStuffObj = m_containerStuffObjs.begin(); c_itStuffObj!=c_iendStuffObj; ++c_itStuffObj ) {
		if ( (*c_itStuffObj)->GetId() == idStuffObj ) {
			uStuffObjIndex = uIndex;
			return TRUE;
		}
		++uIndex;
	}
	
	return FALSE;
}