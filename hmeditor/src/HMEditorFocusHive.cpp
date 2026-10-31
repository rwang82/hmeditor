#include "stdafx.h"
#include "HMEditorFocusHive.h"
#include "MemFuncPack.h"
#include <assert.h>

HMEditorFocusHive::HMEditorFocusHive()
: m_hEventCancelAccess( NULL )
, m_hEventAccessSafe( NULL ) {
	_Init();
}

HMEditorFocusHive::~HMEditorFocusHive() {
	DWORD dwWait;

	::SetEvent( m_hEventCancelAccess );
	dwWait = ::WaitForSingleObject( m_hEventAccessSafe, INFINITE );
	if ( dwWait == WAIT_OBJECT_0 ) {
		// Occupy m_hEventAccessSafe.
	} else {
		assert( FALSE );
	}
	//
	_ClearAllRoom();
	//
	_UnInit();
}

HMEditorFocusHive* HMEditorFocusHive::GetInstance() {
	static HMEditorFocusHive s_instance;
	return &s_instance;
}

void HMEditorFocusHive::_ClearAllRoom() {
	m_mapFocusType2Root.clear();
}


void HMEditorFocusHive::_UnInit() {

	if ( m_hEventAccessSafe )
		::CloseHandle( m_hEventAccessSafe );
	m_hEventAccessSafe = NULL;

	if ( m_hEventCancelAccess )
		::CloseHandle( m_hEventCancelAccess );
	m_hEventCancelAccess = NULL;
}

void HMEditorFocusHive::_Init() {
	if ( m_hEventCancelAccess || m_hEventAccessSafe ) {
		assert( FALSE );
		return;
	}

	m_hEventAccessSafe = ::CreateEvent( NULL, FALSE, TRUE, NULL );
	m_hEventCancelAccess = ::CreateEvent( NULL, FALSE, FALSE, NULL );
}

BOOL HMEditorFocusHive::_SafeEnterFunc() {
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

void HMEditorFocusHive::_SafeExitFunc() {
	::SetEvent( m_hEventAccessSafe );
}

BOOL HMEditorFocusHive::LetMeIn( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot ) {
	if ( !_SafeEnterFunc() )
		return FALSE;
	CMemFuncPack mfpkSafeExit( this, &HMEditorFocusHive::_SafeExitFunc );

	return _LetMeIn( eFocusType, pEditorRoot );
}

BOOL HMEditorFocusHive::LetMeOut( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot ) {
	if ( !_SafeEnterFunc() )
		return FALSE;
	CMemFuncPack mfpkSafeExit( this, &HMEditorFocusHive::_SafeExitFunc );

	return _LetMeOut( eFocusType, pEditorRoot );
}

BOOL HMEditorFocusHive::HasFocusOwner( ENUMFOCUSTYPE eFocusType ) {
	if ( !_SafeEnterFunc() )
		return FALSE;
	CMemFuncPack mfpkSafeExit( this, &HMEditorFocusHive::_SafeExitFunc );

	return _HasFocusOwner( eFocusType );
}

BOOL HMEditorFocusHive::LetMeOut( const HMEditorRoot* pEditorRoot ) {
	if ( !_SafeEnterFunc() )
		return FALSE;
	CMemFuncPack mfpkSafeExit( this, &HMEditorFocusHive::_SafeExitFunc );

	return _LetMeOut( pEditorRoot );
}

BOOL HMEditorFocusHive::IsIAmHere( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot ) {
	if ( !_SafeEnterFunc() )
		return FALSE;
	CMemFuncPack mfpkSafeExit( this, &HMEditorFocusHive::_SafeExitFunc );

	return _IsIAmHere( eFocusType, pEditorRoot );
}

const HMEditorRoot* HMEditorFocusHive::GetFocusOwner( ENUMFOCUSTYPE eFocusType ) {
	if ( !_SafeEnterFunc() )
		return NULL;
	CMemFuncPack mfpkSafeExit( this, &HMEditorFocusHive::_SafeExitFunc );

	focustype2root_map_type::const_iterator citType2Root = m_mapFocusType2Root.find( eFocusType );
	if ( citType2Root == m_mapFocusType2Root.end() )
		return NULL;
	return citType2Root->second;
}

BOOL HMEditorFocusHive::_LetMeIn( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot )
		return FALSE;

	m_mapFocusType2Root[ eFocusType ] = pEditorRoot;
	return TRUE;
}

BOOL HMEditorFocusHive::_LetMeOut( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot )
		return FALSE;
	focustype2root_map_type::iterator itType2Root;
	const HMEditorRoot* pRootCur = NULL;

	itType2Root = m_mapFocusType2Root.find( eFocusType );
	if ( itType2Root != m_mapFocusType2Root.end() ) {
		pRootCur = itType2Root->second;
		if ( pRootCur == pEditorRoot ) {
			m_mapFocusType2Root.erase( itType2Root );
		}
	}
	
	return TRUE;
}

BOOL HMEditorFocusHive::_HasFocusOwner( ENUMFOCUSTYPE eFocusType ) {
	focustype2root_map_type::iterator itType2Root;
	const HMEditorRoot* pEditorRoot = NULL;

	itType2Root = m_mapFocusType2Root.find( eFocusType );
	if ( itType2Root == m_mapFocusType2Root.end() )
		return FALSE;
	pEditorRoot = itType2Root->second;
	return ( pEditorRoot != NULL );
}

BOOL HMEditorFocusHive::_LetMeOut( const HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot )
		return FALSE;
	focustype2root_map_type::iterator itType2Root, iendType2Root;
	const HMEditorRoot* pRootCur = NULL;

	iendType2Root = m_mapFocusType2Root.end();
	for ( itType2Root = m_mapFocusType2Root.begin(); itType2Root!=iendType2Root; ++itType2Root ) {
		pRootCur = itType2Root->second;
		if ( pRootCur == pEditorRoot ) {
			itType2Root->second = NULL; // let's it out.
		}
	}
	
	return TRUE;
}

BOOL HMEditorFocusHive::_IsIAmHere( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot )
		return FALSE;
	focustype2root_map_type::iterator itType2Root;
	const HMEditorRoot* pRootCur = NULL;

	itType2Root = m_mapFocusType2Root.find( eFocusType );
	if ( itType2Root != m_mapFocusType2Root.end() ) {
		pRootCur = itType2Root->second;
		return pRootCur == pEditorRoot;
	}
	return FALSE;
}



