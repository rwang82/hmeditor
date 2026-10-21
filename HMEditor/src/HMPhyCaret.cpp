#include "stdafx.h"
#include "HMPhyCaret.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include "HMEditorDefs.h"
#include <assert.h>
//
#define PHYCARETFLAG_NONE (0x00000000)
#define PHYCARETFLAG_VISIBLE (0x00000001)
#define PHYCARETFLAG_EXITTHREAD (0x00000002)
#define PHYCARETFLAG_DELAY_BLINK_1_TIME (0x00000004)
#define PHYCARETFLAG_OWN_FOCUS (0x00000008)

//
struct DCTPParam {
	HMPhyCaret* m_pPhyCaret;
};
//
HMPhyCaret::HMPhyCaret()
: m_hWndAttached( NULL ) 
, m_eState( EPHYCARET_STATE_WRITE )
, m_hEventAccessSafe( NULL )
, m_hEventCancelAccess( NULL )
, m_hDrawCaretThread( NULL )
, m_uFlag( PHYCARETFLAG_NONE )
, m_uBlinkTime( 500 ) {
	memset( &m_PosCur, 0, sizeof(PosDescribe) );
	m_hEventAccessSafe = ::CreateEvent( NULL, FALSE, TRUE, NULL );
	m_hEventCancelAccess = ::CreateEvent( NULL, FALSE, FALSE, NULL );
}

HMPhyCaret::~HMPhyCaret() {
	_ClearAll();
}

void HMPhyCaret::AttachToWnd( HWND hWndDest ) {
	if ( !_SafeEnterFunc() )
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &HMPhyCaret::_SafeExitFunc );

	if ( m_hWndAttached ) {
		_DrawCaretToOrigin();
	}
	m_hWndAttached = hWndDest;

	// set focus state.
	_SetFocusState( m_hWndAttached == ::GetFocus() );
}

void HMPhyCaret::MoveTo( int x, int y, int nWidth, int nHeight ) {
	if ( !_SafeEnterFunc() )
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &HMPhyCaret::_SafeExitFunc );
	
	if ( ( m_PosCur.m_nXPos == x )
		&& ( m_PosCur.m_nYPos == y )
		&& ( m_PosCur.m_nWidth == nWidth )
		&& ( m_PosCur.m_nHeight == nHeight ) ) {
		return;
	}
	
	// reset to origin
	_DrawCaretToOrigin();
	
	// set new position.
	m_PosCur.m_nXPos = x;
	m_PosCur.m_nYPos = y;
	m_PosCur.m_nWidth = nWidth;
	m_PosCur.m_nHeight = nHeight;
	_DoInvertCaret( &m_PosCur );
	m_eState = EPHYCARET_STATE_BLACK;

	// set PHYCARETFLAG_DELAY_BLINK_1_TIME flag.
	m_uFlag |= PHYCARETFLAG_DELAY_BLINK_1_TIME;

	//
	if ( !_IsStartDrawCaret() ) {
		_StartDrawCaretThread();
	}
}

BOOL HMPhyCaret::GetCurPos( PosDescribe* pPosDescribe ) {
	if ( !pPosDescribe )
		return FALSE;
	*pPosDescribe = m_PosCur;
	return TRUE;
}

BOOL HMPhyCaret::IsVisible() { 
	if ( !_SafeEnterFunc() )
		return FALSE;
	CMemFuncPack mfpkSafeExit( this, &HMPhyCaret::_SafeExitFunc );

	return m_uFlag & PHYCARETFLAG_VISIBLE;
}

void HMPhyCaret::SetVisible( BOOL bShow ) {
	if ( !_SafeEnterFunc() )
		return;
	CMemFuncPack mfpkSafeExit( this, &HMPhyCaret::_SafeExitFunc );
	
	if ( bShow ) { // set to visible
		if ( m_uFlag & PHYCARETFLAG_VISIBLE ) {
			return;
		} else {
			m_uFlag |= PHYCARETFLAG_VISIBLE; // add PHYCARETFLAG_VISIBLE flag.
		}
	} else { // set to invisible
		if ( !( m_uFlag & PHYCARETFLAG_VISIBLE ) ) {
			return;
		} else {
			_DrawCaretToOrigin();
			m_uFlag &= ~PHYCARETFLAG_VISIBLE; // cancel PHYCARETFLAG_VISIBLE flag.
		}
	}
}

void HMPhyCaret::SetFocusState( BOOL bOwnFocus ) {
	if ( !_SafeEnterFunc() )
		return;
	CMemFuncPack mfpkSafeExit( this, &HMPhyCaret::_SafeExitFunc );

	_SetFocusState( bOwnFocus );
}

void HMPhyCaret::_SetFocusState( BOOL bOwnFocus ) {
	if ( bOwnFocus ) {
		if ( m_uFlag & PHYCARETFLAG_OWN_FOCUS ) {
			return;
		} else {
			m_uFlag |= PHYCARETFLAG_OWN_FOCUS; // add PHYCARETFLAG_OWN_FOCUS flag.
		}
	} else {
		if ( !( m_uFlag & PHYCARETFLAG_OWN_FOCUS ) ) {
			return;
		} else {
			_DrawCaretToOrigin();
			m_uFlag &= ~PHYCARETFLAG_OWN_FOCUS; // cancel PHYCARETFLAG_OWN_FOCUS flag.
		}
	}

}

void HMPhyCaret::_StartDrawCaretThread() {
	if ( m_hDrawCaretThread ) {
		assert( FALSE );
		return;
	}
	DCTPParam* pDCTPParam = NULL;
	DWORD dwThreadId;

	pDCTPParam = new DCTPParam();
	pDCTPParam->m_pPhyCaret = this;
	m_hDrawCaretThread = ::CreateThread( NULL, 0, DrawCaretThreadProc, (LPVOID)pDCTPParam, 0, &dwThreadId );
}

void HMPhyCaret::_ClearAll() {
	DWORD dwWait;

	// set exit flag under the access lock, to avoid racing with the blink thread.
	if ( _SafeEnterFunc() ) {
		m_uFlag |= PHYCARETFLAG_EXITTHREAD;
		_SafeExitFunc();
	}
	::SetEvent( m_hEventCancelAccess );
	if ( m_hDrawCaretThread ) {
		dwWait = ::WaitForSingleObject( m_hDrawCaretThread, INFINITE );
		if ( dwWait == WAIT_OBJECT_0 ) {
			
		} else {
			assert( FALSE );
		}
	}
	
	::CloseHandle( m_hEventCancelAccess );
	::CloseHandle( m_hEventAccessSafe );
	m_hEventCancelAccess = NULL;
	m_hEventAccessSafe = NULL;
}


BOOL HMPhyCaret::_SafeEnterFunc() {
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

void HMPhyCaret::_SafeExitFunc() {
	::SetEvent( m_hEventAccessSafe );
}

DWORD WINAPI HMPhyCaret::DrawCaretThreadProc( LPVOID lpParameter ) {
	DCTPParam* pDCTPParam = NULL;
	HMPhyCaret* pPhyCaret = NULL;
	HANDLE aryEvent[ 2 ];
	DWORD dwWait;
			
	// get pPhyCaret
	pDCTPParam = ( DCTPParam* )lpParameter; 
	if ( !pDCTPParam ) {
		assert( FALSE );
		return 0;
	}
	pPhyCaret = pDCTPParam->m_pPhyCaret;
	delete pDCTPParam;
	pDCTPParam = NULL;
	//
	CMemFuncPack mfpkDrawCaretToOrigin( pPhyCaret, &HMPhyCaret::_DrawCaretToOrigin );
	aryEvent[ 0 ] = pPhyCaret->m_hEventCancelAccess;	
	aryEvent[ 1 ] = pPhyCaret->m_hEventAccessSafe;
	// start loop.
	while ( 1 )
	{
		// waiting pPhyCaret->m_uBlinkTime per blink.
		dwWait = ::WaitForSingleObject( pPhyCaret->m_hEventCancelAccess, pPhyCaret->m_uBlinkTime );
		if ( dwWait == WAIT_OBJECT_0 ) {
			break;
		} else {
			// it's time up, enter next loop.
		}

		//
		dwWait = ::WaitForMultipleObjects( 2, aryEvent, FALSE, INFINITE );
		if ( dwWait == WAIT_OBJECT_0 ) { // pPhyCaret->m_hEventCancelAccess
			break;
		} else if ( dwWait != ( WAIT_OBJECT_0 + 1 ) ) {
			assert( FALSE );
		}
		// occupy pPhyCaret->m_hEventAccessSafe
		CFuncPack fpkSetEvent( ::SetEvent, pPhyCaret->m_hEventAccessSafe );	
				
		if ( pPhyCaret->m_uFlag & PHYCARETFLAG_EXITTHREAD ) {
			break;
		}

		// check if need skip blink 1 time.
		if ( pPhyCaret->m_uFlag & PHYCARETFLAG_DELAY_BLINK_1_TIME ) {
			pPhyCaret->m_uFlag &= ~PHYCARETFLAG_DELAY_BLINK_1_TIME;
			continue; 
		}
		
		if ( ( pPhyCaret->m_uFlag & PHYCARETFLAG_VISIBLE )
			&& ( pPhyCaret->m_uFlag & PHYCARETFLAG_OWN_FOCUS ) ) {
			//pPhyCaret->_Blink1Frame();
			::PostMessage( pPhyCaret->m_hWndAttached, WM_HMEDITOR_PHYCARET_BLINK1FRAME, (WPARAM)pPhyCaret, 0 );
		} else {
			//pPhyCaret->_DrawCaretToOrigin();
			if ( pPhyCaret->GetCurState() != HMPhyCaret::EPHYCARET_STATE_WRITE )
				::PostMessage( pPhyCaret->m_hWndAttached, WM_HMEDITOR_PHYCARET_DRAW2ORIGIN, (WPARAM)pPhyCaret, 0 );
		}
		
		// let's other operation can access HMPhyCaret object.
		fpkSetEvent.Do(); 
	}
	
	return 0;
}

void HMPhyCaret::_Blink1Frame() {
	if ( m_eState == EPHYCARET_STATE_WRITE ) {
		_DoInvertCaret( &m_PosCur );
		m_eState = EPHYCARET_STATE_BLACK;
	} else if ( m_eState == EPHYCARET_STATE_BLACK ) {
		_DoInvertCaret( &m_PosCur );
		m_eState = EPHYCARET_STATE_WRITE;
	} else {
		assert( FALSE );
	}
}

void HMPhyCaret::_DrawCaretToOrigin() {
	if ( m_eState == EPHYCARET_STATE_WRITE ) {
		return;
	} else if ( m_eState == EPHYCARET_STATE_BLACK ) {
		_DoInvertCaret( &m_PosCur );
		m_eState = EPHYCARET_STATE_WRITE;
	} else {
		assert( FALSE );
	}
}

BOOL HMPhyCaret::_DoInvertCaret( PosDescribe* pPosDescribe ) {
	if ( !pPosDescribe || !m_hWndAttached ) {
		assert( FALSE );
		return FALSE;
	}
	HDC hDC;
	RECT rcInvert;
	BOOL bRet = FALSE;

	rcInvert.left = pPosDescribe->m_nXPos;
	rcInvert.right = pPosDescribe->m_nXPos + pPosDescribe->m_nWidth;
	rcInvert.top = pPosDescribe->m_nYPos;
	rcInvert.bottom = pPosDescribe->m_nYPos + pPosDescribe->m_nHeight;
	//
	hDC = ::GetDC( m_hWndAttached );
	bRet = ::InvertRect( hDC, &rcInvert );
	::ReleaseDC( m_hWndAttached, hDC );

	return bRet;
}

