#include "stdafx.h"
#include "PicObjDepositoryTS.h"
#include "PicObjGif.h"
#include "PicObjGdiplus.h"
#include "HMEditorMisc.h"
#include "MemFuncPack.h"
#include "FuncPack.h"
#include <assert.h>
//
CPicObjDepositoryTS::PicObjDataTS::PicObjDataTS( PicObjBase* pPicObj ) 
: m_uRefCount( 1 )
, m_pPicObj( pPicObj )
, m_hEventCanOccupy( NULL )
, m_hEventCancelAccess( NULL ) {
	m_hEventCanOccupy = ::CreateEvent( NULL, FALSE, TRUE, NULL );
	m_hEventCancelAccess = ::CreateEvent( NULL, FALSE, FALSE, NULL );
}
//
CPicObjDepositoryTS::PicObjDataTS::~PicObjDataTS() {
	assert( m_uRefCount == 0 );
	assert( m_pPicObj );
	DWORD dwWait;
	
	//
	::SetEvent( m_hEventCancelAccess );
	dwWait = ::WaitForSingleObject( m_hEventCanOccupy, INFINITE );
	if ( dwWait == WAIT_OBJECT_0 ) {
		
	} else {
		assert( FALSE );
	}

	if ( m_pPicObj )
		delete m_pPicObj;
	m_pPicObj = NULL;

	::CloseHandle( m_hEventCanOccupy );
	::CloseHandle( m_hEventCancelAccess );
}
//
BOOL CPicObjDepositoryTS::PicObjDataTS::GetOccupy() {
	HANDLE aryEvent[2];
	DWORD dwWait;

	aryEvent[ 0 ] = m_hEventCancelAccess;
	aryEvent[ 1 ] = m_hEventCanOccupy;
	dwWait = ::WaitForMultipleObjects( 2, aryEvent, FALSE, INFINITE );
	switch ( dwWait )
	{
	case WAIT_OBJECT_0:
		{
			return FALSE;
		}
		break;
	case WAIT_OBJECT_0 + 1:
		{
			return TRUE;
		}
		break;
	default:
		break;
	}

	assert( FALSE );
	return FALSE;
}
//
void CPicObjDepositoryTS::PicObjDataTS::ReleaseOccupy() {
	::SetEvent( m_hEventCanOccupy );
}
//
CPicObjDepositoryTS::CPicObjDepositoryTS()
: m_hEventAccessSafe( NULL )
, m_hEventCancelAccess( NULL ) {
	m_hEventAccessSafe = ::CreateEvent( NULL, FALSE, TRUE, NULL );
	m_hEventCancelAccess = ::CreateEvent( NULL, FALSE, FALSE, NULL );
}

CPicObjDepositoryTS::~CPicObjDepositoryTS() {
	assert( m_hEventAccessSafe );
	assert( m_hEventCancelAccess );
	DWORD dwWait;

	::SetEvent( m_hEventCancelAccess );
	dwWait = ::WaitForSingleObject( m_hEventAccessSafe, INFINITE );
	if ( dwWait == WAIT_OBJECT_0 ) {
		_ClearAllPicObj();
	} else {
		assert( FALSE );
	}
	::CloseHandle( m_hEventAccessSafe );
	::CloseHandle( m_hEventCancelAccess );

}

CPicObjDepositoryTS* CPicObjDepositoryTS::GetInstance() {
	static CPicObjDepositoryTS s_instance;
	return &s_instance;
}

BOOL CPicObjDepositoryTS::_SafeEnterFunc() {
	HANDLE aryEvent[2];
	DWORD dwWaitRet;

	aryEvent[0] = m_hEventCancelAccess;
	aryEvent[1] = m_hEventAccessSafe;
	dwWaitRet = ::WaitForMultipleObjects( 2, aryEvent, FALSE, INFINITE );
	switch ( dwWaitRet )
	{
	case WAIT_OBJECT_0:
		{
			return FALSE;
		}
		break;
	case WAIT_OBJECT_0 + 1:
		{
			return TRUE;
		}
		break;
	default:
		break;
	}

	return FALSE;
}

void CPicObjDepositoryTS::_SafeExitFunc() {
	::SetEvent( m_hEventAccessSafe );
}

BOOL CPicObjDepositoryTS::CreatePicObj( const string_type& strFilePath, picobj_id_type& idPicObj ) {
	if ( 0 != _taccess( strFilePath.c_str(), 0 ) ) 
		return FALSE;
	if ( !_SafeEnterFunc() )
		return FALSE;
	CMemFuncPack mfpkSafeExitFunc( this, &CPicObjDepositoryTS::_SafeExitFunc );
	PicObjBase* pNewPicObj = NULL;
	const TCHAR* pPosExtDot = NULL;

	if ( _HasPicObj( strFilePath, &idPicObj ) ) {
		PicObjDataTS* pPicObjData = NULL;

		pPicObjData = _GetPicObjData( idPicObj );
		if ( !pPicObjData ) {
			assert( FALSE );
			return FALSE;
		}
		++( pPicObjData->m_uRefCount );
		return idPicObj != TSPICOBJID_INVALID;
	}
	
	if ( ::IsGifFile( strFilePath ) ) {
		pNewPicObj = new PicGifObject( strFilePath );
	} else {
		pNewPicObj = new PicGdipObject( strFilePath );
	}
	
	if ( !pNewPicObj || !pNewPicObj->IsValid() ) {
		TCHAR szMsg[ 512 ];
		_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("HMEditor: create picture object failed, path:%s\n"), strFilePath.c_str() );
		::OutputDebugString( szMsg );
		if ( pNewPicObj )
			delete pNewPicObj;
		pNewPicObj = NULL;
		return FALSE;
	}

	idPicObj = _allocateId();
	m_mapId2PicData[ idPicObj ] = new PicObjDataTS( pNewPicObj );
	return TRUE;
}

CPicObjDepositoryTS::PicObjDataTS* CPicObjDepositoryTS::_GetPicObjData( picobj_id_type idPicObj ) {
	picid2data_map_type::iterator itPicId2Data;

	itPicId2Data = m_mapId2PicData.find( idPicObj );
	if ( itPicId2Data!=m_mapId2PicData.end() ) {
		return itPicId2Data->second;
	}

	return NULL;
}

BOOL CPicObjDepositoryTS::GetPicObj( picobj_id_type idPicObj, PicObjBase** ppPicObj ) {
	if ( !ppPicObj ) return FALSE;
	if ( !_SafeEnterFunc() )
		return FALSE;
	CMemFuncPack mfpkSafeExitFunc( this, &CPicObjDepositoryTS::_SafeExitFunc );
	picid2data_map_type::iterator itPicId2Data;
	PicObjDataTS* pPicObjDataTS = NULL;
	
	itPicId2Data = m_mapId2PicData.find( idPicObj );
	if ( itPicId2Data!=m_mapId2PicData.end() ) {
		pPicObjDataTS = itPicId2Data->second;
		++( pPicObjDataTS->m_uRefCount );
		// let other access to CPicObjDepositoryTS
		mfpkSafeExitFunc.Do();
		// Occupy pPicObjDataTS.
		if ( !pPicObjDataTS->GetOccupy() ) {
			--( pPicObjDataTS->m_uRefCount );
			return FALSE;
		}
		
		*ppPicObj = pPicObjDataTS->m_pPicObj;
		return TRUE;
	}

	return FALSE;
}

void CPicObjDepositoryTS::DestroyPicObj( picobj_id_type idPicObj ) {
	if ( !_SafeEnterFunc() )
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &CPicObjDepositoryTS::_SafeExitFunc );
	picid2data_map_type::iterator itPicId2Data;
	PicObjDataTS* pPicDataTS = NULL;

	itPicId2Data = m_mapId2PicData.find( idPicObj );
	if ( itPicId2Data != m_mapId2PicData.end() ) {
		pPicDataTS = itPicId2Data->second;
		--( pPicDataTS->m_uRefCount );
		if ( pPicDataTS->m_uRefCount == 0 ) {
			delete pPicDataTS;
			pPicDataTS = NULL;
			m_mapId2PicData.erase( itPicId2Data );
			return;
		}
	}
}

void CPicObjDepositoryTS::ReleasePicObj( picobj_id_type idPicObj ) {
	if ( !_SafeEnterFunc() )
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &CPicObjDepositoryTS::_SafeExitFunc );
	picid2data_map_type::iterator itPicId2Data;
	PicObjDataTS* pPicDataTS = NULL;
	
	itPicId2Data = m_mapId2PicData.find( idPicObj );
	if ( itPicId2Data != m_mapId2PicData.end() ) {
		pPicDataTS = itPicId2Data->second;
		--( pPicDataTS->m_uRefCount );
		if ( pPicDataTS->m_uRefCount == 0 ) {
			assert( FALSE );
			delete pPicDataTS;
			pPicDataTS = NULL;
			m_mapId2PicData.erase( itPicId2Data );
			return;
		} else {
			pPicDataTS->ReleaseOccupy();
		}
	}
}

void CPicObjDepositoryTS::Shutdown() {
	if ( !_SafeEnterFunc() )
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &CPicObjDepositoryTS::_SafeExitFunc );

	_ClearAllPicObj();
}

void CPicObjDepositoryTS::_ClearAllPicObj() {
	picid2data_map_type::iterator itPicId2Data, iendPicId2Data;
	PicObjDataTS* pPicData = NULL;

	iendPicId2Data = m_mapId2PicData.end();
	for ( itPicId2Data = m_mapId2PicData.begin(); itPicId2Data!=iendPicId2Data; ++itPicId2Data ) {
		pPicData = itPicId2Data->second;
		pPicData->m_uRefCount = 0;
		delete pPicData;
		pPicData = NULL;
	}
	m_mapId2PicData.clear();
}

unsigned int CPicObjDepositoryTS::_allocateId() {
	static unsigned int s_idBase = TSPICOBJID_BEGIN;
	return ++s_idBase;
}

BOOL CPicObjDepositoryTS::_HasPicObj( picobj_id_type idPicObj ) const {
	picid2data_map_type::const_iterator c_itPicId2Data;

	c_itPicId2Data = m_mapId2PicData.find( idPicObj );
	return c_itPicId2Data != m_mapId2PicData.end();
}

BOOL CPicObjDepositoryTS::_HasPicObj( const string_type& strFilePath, picobj_id_type* pPicObjId ) const {
	picid2data_map_type::const_iterator c_itPicId2Data, c_iendPicId2Data;
	PicObjDataTS* pPicData = NULL;
	PicObjBase* pPicObj = NULL;
	
	c_iendPicId2Data = m_mapId2PicData.end();
	for ( c_itPicId2Data = m_mapId2PicData.begin(); c_itPicId2Data!=c_iendPicId2Data; ++c_itPicId2Data ) {
		pPicData = c_itPicId2Data->second;
		pPicObj = pPicData->m_pPicObj;
		if ( 0 == _tcsicmp( pPicObj->GetFilePath(), strFilePath.c_str() ) ) {
			if ( pPicObjId ) {
				*pPicObjId = c_itPicId2Data->first;
			}
			return TRUE;
		}
	}

	return FALSE;
}
