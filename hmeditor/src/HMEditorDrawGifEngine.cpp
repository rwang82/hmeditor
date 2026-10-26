#include "stdafx.h"
#include "HMEditorDrawGifEngine.h"
#include "HMEditor.h"
#include "PicObjGif.h"
#include "PicObjDepositoryTS.h"
#include "HMEditorEventDefs.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorData.h"
#include "HMPhyCaret.h"
#include "StuffObjPicGif.h"
#include "MemFuncPack.h"
#include "FuncPack.h"
#include <assert.h>
//
#define DGFFLAG_NONE (0x00000000)
#define DGFFLAG_EXITTHREAD (0x00000001)
//
#define DEFAULT_FRAME_DELAY (100)
#define DEFAULT_GIFENGINE_TRIGGER_DELAY (16)
//
struct DGTTPParam {
	HMEditorDrawGifEngine* m_pDrawGifEngine;
};
//
HMEditorDrawGifEngine::GifObjInfo::GifObjInfo( unsigned int uPicGifId ) 
: m_uCurFrameIndex( 0 )
, m_dwCurFrameTime( ::GetTickCount() )
, m_uFrameCount( 0 ) {
	PicObjBase* pPicObjBase = NULL;
	PicGifObject* pPicGifObj = NULL;
	unsigned int uFrameIndex;
	unsigned int uFrameDelay;
	
	if ( TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( uPicGifId, &pPicObjBase ) ) {
		CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, uPicGifId );
		if ( !pPicObjBase ) {
			assert( FALSE );
		}
		pPicGifObj = ( PicGifObject* )pPicObjBase;
		// get m_uFrameCount
		m_uFrameCount = pPicGifObj->GetFrameCount();
		// get m_containerFrameDelay
		m_containerFrameDelay.clear();
		for ( uFrameIndex = 0; uFrameIndex < m_uFrameCount; ++uFrameIndex ) {
			uFrameDelay = DEFAULT_FRAME_DELAY ;
			if ( !pPicGifObj->GetFrameDelay( uFrameIndex, uFrameDelay ) ) {
				assert( FALSE );
			}
			if ( 0 == uFrameDelay ) {
				uFrameDelay = DEFAULT_FRAME_DELAY;
			}
			m_containerFrameDelay.push_back( uFrameDelay );
		}
	} else {
		assert( FALSE );
	}
}

HMEditorDrawGifEngine::GifObjInfo::~GifObjInfo() {

}
//
HMEditorDrawGifEngine::HMEditorDrawGifEngine( HMEditorRoot* pEditorRoot ) 
: m_pEditorRoot( pEditorRoot )
, m_hEventAccessSafe( NULL )
, m_hEventCancelAccess( NULL )
, m_hEventExitTriggerThread( NULL )
, m_hThreadDrawGifTrigger( NULL )
, m_uFlag( DGFFLAG_NONE )
, m_uTriggerDelayMS( DEFAULT_GIFENGINE_TRIGGER_DELAY )
, m_hEventAccessNeedDrawContainer( NULL )
, hWndDrawGif( NULL ) {
	m_hEventAccessSafe = ::CreateEvent( NULL, FALSE, TRUE, NULL );
	m_hEventCancelAccess = ::CreateEvent( NULL, FALSE, FALSE, NULL );
	m_hEventExitTriggerThread = ::CreateEvent( NULL, FALSE, FALSE, NULL );
	m_hEventAccessNeedDrawContainer = ::CreateEvent( NULL, FALSE, TRUE, NULL );
}

HMEditorDrawGifEngine::~HMEditorDrawGifEngine() {
	assert( m_hEventAccessSafe );
	assert( m_hEventCancelAccess );
	DWORD dwWait;

	m_uFlag = DGFFLAG_EXITTHREAD;
	::SetEvent( m_hEventCancelAccess );
	::SetEvent( m_hEventExitTriggerThread );
	if ( m_hThreadDrawGifTrigger ) {
		dwWait = ::WaitForSingleObject( m_hThreadDrawGifTrigger, INFINITE );
		::CloseHandle( m_hThreadDrawGifTrigger );   // the handle was never closed anywhere
		m_hThreadDrawGifTrigger = NULL;
		if ( dwWait == WAIT_OBJECT_0 ) {
			_ClearAllGifInfo();
		} else {
			assert( FALSE );
		}
	} else {
		// the trigger thread was never started, or already self-stopped
		// when the last GIF left the document - nothing to join
		_ClearAllGifInfo();
	}
	//
	_ClearNeedDraw();
	//
	::CloseHandle( m_hEventAccessSafe );
	::CloseHandle( m_hEventCancelAccess );
	::CloseHandle( m_hEventExitTriggerThread );
	::CloseHandle( m_hEventAccessNeedDrawContainer );
}

void HMEditorDrawGifEngine::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORWNDMSGSINK_EVENT_MSG:
		{
			_OnHMEDITORWNDMSGSINK_EVENT_MSG( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJ:
		{
			_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJ( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJS:
		{
			_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );

		}
		break;
	case HMEDITORDATA_EVENT_ERASING_STUFFOBJ:
		{
			_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJ( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_ERASING_STUFFOBJS:
		{
			_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORVIEW_EVENT_ATTACHWINDOW:
		{
			_OnHMEDITORVIEW_EVENT_ATTACHWINDOW( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void HMEditorDrawGifEngine::_OnHMEDITORVIEW_EVENT_ATTACHWINDOW( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORVIEW_EVENT_ATTACHWINDOW ) {
		assert( FALSE );
		return;
	}
	HWND hWndAttach;

	hWndAttach = (HWND)pEventParam;
	hWndDrawGif = hWndAttach;
}

void HMEditorDrawGifEngine::_OnHMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	HMEditorWndMsg* pWndMsg = (HMEditorWndMsg*)pEventParam;
	if ( !pWndMsg ) return;

	switch ( pWndMsg->m_message ) 
	{
	case WM_HMEDITOR_DRAWGIFTRIGGER:
		{
			_On_WM_HMEDITOR_DRAWGIFTRIGGER( pWndMsg );
		}
		break;
	default:
		break;
	}

}

void HMEditorDrawGifEngine::_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_INSERT_STUFFOBJS ) {
		assert( FALSE );
		return;
	}
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	stuffobj_container_type* pContainerStuffObj = NULL;
	stuffobj_container_type containerStuffObjGifType;
	unsigned int uIndexInsert;
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj = NULL;
	CStuffObjPicGif* pStuffObjPicGif = NULL;

	pContainerStuffObj = ( stuffobj_container_type* )pEventParam;
	uIndexInsert = pEventParam2;
	if ( !pContainerStuffObj || ( pContainerStuffObj->size() == 0 ) ) {
		assert( FALSE );
		return;
	}
	//
	if ( !_FilterGifObj( *pContainerStuffObj, containerStuffObjGifType ) ) {
		assert( FALSE );
		return;
	}
	//
	if ( !_SafeEnterFunc() ) 
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &HMEditorDrawGifEngine::_SafeExitFunc );
	//
	iendStuffObj = containerStuffObjGifType.end();
	for ( itStuffObj = containerStuffObjGifType.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = *itStuffObj;
		if ( pStuffObj->GetType() != STUFFOBJTYPE_PICGIF ) {
			assert( FALSE );
			return;
		}
		pStuffObjPicGif = (CStuffObjPicGif*)pStuffObj;
		//
		if( !_AddStuffObjPicGif( pStuffObjPicGif ) ) {
			assert( FALSE );
		}
	}

	// check if need start "DrawGifTrigger" thread.
	_CheckIsNeedStartTriggerThread();
}

void HMEditorDrawGifEngine::_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_INSERT_STUFFOBJ ) {
		assert( FALSE );
		return;
	}
	StuffObjBase* pNewStuffObj = NULL;
	CStuffObjPicGif* pStuffObjPicGif = NULL;
	
	pNewStuffObj = (StuffObjBase*)pEventParam;
	if ( !pNewStuffObj || ( pNewStuffObj->GetType() != STUFFOBJTYPE_PICGIF ) ) {
		return;
	}
	pStuffObjPicGif = ( CStuffObjPicGif* )pNewStuffObj;
	//
	if ( !_SafeEnterFunc() ) 
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &HMEditorDrawGifEngine::_SafeExitFunc );

	//
	_AddStuffObjPicGif( pStuffObjPicGif );
	
	// check if need start "DrawGifTrigger" thread.
	_CheckIsNeedStartTriggerThread();
}

BOOL HMEditorDrawGifEngine::_FilterGifObj( const stuffobj_container_type& containerStuffObjSrc, stuffobj_container_type& containerStuffObjGifType ) {
	stuffobj_container_type::const_iterator citStuffObj, ciendStuffObj;
	StuffObjBase* pStuffObjTmp = NULL;
	
	containerStuffObjGifType.clear();
	ciendStuffObj = containerStuffObjSrc.end();
	for ( citStuffObj = containerStuffObjSrc.begin(); citStuffObj!=ciendStuffObj; ++citStuffObj ) {
		pStuffObjTmp = *citStuffObj;
		if ( pStuffObjTmp->GetType() == STUFFOBJTYPE_PICGIF ) {
			containerStuffObjGifType.push_back( pStuffObjTmp );
		}
	}

	return TRUE;
}

BOOL HMEditorDrawGifEngine::_FilterGifObjId( const stuffobjid_container_type& containerIdSrc, stuffobjid_container_type& containerStuffObjIdGifType ) {
	stuffobj_container_type containerStuffObjSrc;
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObjTmp = NULL;

	containerStuffObjIdGifType.clear();
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( containerIdSrc, containerStuffObjSrc ) ) {
		assert( FALSE );
		return FALSE;
	}
	//
	iendStuffObj = containerStuffObjSrc.end();
	for ( itStuffObj = containerStuffObjSrc.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObjTmp = *itStuffObj;
		if ( pStuffObjTmp->GetType() == STUFFOBJTYPE_PICGIF ) {
			containerStuffObjIdGifType.push_back( pStuffObjTmp->GetId() );
		}
	}

	return TRUE;
}

void HMEditorDrawGifEngine::_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_ERASING_STUFFOBJS ) {
		assert( FALSE );
		return;
	}
	typedef std::deque< unsigned int > stuffobjid_container_type;
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	stuffobjid_container_type* pContainerIdNeedErase;
	stuffobjid_container_type containerStuffObjIdGifType;
	stuffobj_container_type containerStuffObjGifType;
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj = NULL;
	CStuffObjPicGif* pStuffObjPicGif = NULL;
	
	//
	pContainerIdNeedErase = (stuffobjid_container_type*)pEventParam;
	if ( !pContainerIdNeedErase || ( pContainerIdNeedErase->size() == 0 ) ) {
		assert( FALSE );
		return;
	}
	if ( !_FilterGifObjId( *pContainerIdNeedErase, containerStuffObjIdGifType ) ) {
		assert( FALSE );
		return;
	}
	// get containerStuffObjGifType
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( containerStuffObjIdGifType, containerStuffObjGifType ) ) {
		assert( FALSE );
		return;
	}
	if ( !_SafeEnterFunc() ) 
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &HMEditorDrawGifEngine::_SafeExitFunc );
	//
	iendStuffObj = containerStuffObjGifType.end();
	for ( itStuffObj = containerStuffObjGifType.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = (*itStuffObj);
		if ( pStuffObj->GetType() != STUFFOBJTYPE_PICGIF ) {
			assert( FALSE );
			continue;
		}
		pStuffObjPicGif = (CStuffObjPicGif*)pStuffObj;
		_RemoveStuffObjPicGif( pStuffObjPicGif );
	}
	
	//
	_CheckIsNeedStopTriggerThread();
}

void HMEditorDrawGifEngine::_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_ERASING_STUFFOBJ ) {
		assert( FALSE );
		return;
	}
	StuffObjBase* pStuffObjErase = NULL;
	CStuffObjPicGif* pStuffObjPicGif = NULL;
	
	pStuffObjErase = (StuffObjBase*)pEventParam;
	if ( !pStuffObjErase || ( pStuffObjErase->GetType() != STUFFOBJTYPE_PICGIF ) ) {
		return;
	}
	pStuffObjPicGif = ( CStuffObjPicGif* )pStuffObjErase;
	//
	if ( !_SafeEnterFunc() ) 
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &HMEditorDrawGifEngine::_SafeExitFunc );
	
	//	
	_RemoveStuffObjPicGif( pStuffObjPicGif );

	//
	_CheckIsNeedStopTriggerThread();
}

void HMEditorDrawGifEngine::_On_WM_HMEDITOR_DRAWGIFTRIGGER( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_HMEDITOR_DRAWGIFTRIGGER ) ) {
		assert( FALSE );
		return;
	}
	if ( (WPARAM)this != pWndMsg->m_wParam ) {
		return; // not send to me, so skip it.
	}
	// during an interactive resize (width-change debounce pending) a full redraw is
	// imminent - skip gif frame drawing now and let the queue be consumed after settle.
	// the gif trigger thread backs off automatically when the queue grows.
	if ( m_pEditorRoot->m_pEditorView->IsWidthMoveDebouncing() ) {
		return;
	}
	//
	if ( !_SafeEnterFunc() ) 
		return;
	CMemFuncPack mfpkSafeExitFunc( this, &HMEditorDrawGifEngine::_SafeExitFunc );
	gifpicid_container_type* pContainerGifNeedDraw = NULL;
	gifpicid_container_type::iterator itGifPicId, iendGifPicId;
	PicObjBase* pPicObjBase = NULL;
	PicGifObject* pPicGifObj = NULL;
	unsigned int uPicGifId;
	gifpicid2info_map_type::iterator itGifId2Info;
	GifObjInfo* pGifObjInfo = NULL;
	gifstuffobj_container_type::iterator itStuffObj, iendStuffObj;
	CStuffObjPicGif* pStuffObjPicGif = NULL;
	RECT rcGifStuffObjInWnd;
	RECT rcViewInWnd;
	RECT rcIntersectDest;

	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	
	if ( !_PopFrontNeedDraw( &pContainerGifNeedDraw ) ) {
		return;
	}
	if ( !pContainerGifNeedDraw ) {
		assert( FALSE );
		return;
	}
	CFuncPack fpkDelGifNeedDraw( gfnDelAnyObj< gifpicid_container_type >, pContainerGifNeedDraw );
	//
	iendGifPicId = pContainerGifNeedDraw->end();
	for ( itGifPicId = pContainerGifNeedDraw->begin(); itGifPicId!=iendGifPicId; ++itGifPicId ) {
		uPicGifId = (*itGifPicId);
		if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( uPicGifId, &pPicObjBase ) ) {
			continue;
		}
		CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, uPicGifId );
		if ( !pPicObjBase ) {
			assert( FALSE );
			continue;
		}
		pPicGifObj = (PicGifObject*)pPicObjBase;
		
		//
		itGifId2Info = m_mapGifPicId2Info.find( uPicGifId );
		if ( itGifId2Info == m_mapGifPicId2Info.end() ) 
			continue; // can't find gif information via uPicGifId, so skip it.
		pGifObjInfo = itGifId2Info->second;
		if ( !pGifObjInfo ) {
			assert( FALSE );
			continue;
		}
		
		// draw 
		iendStuffObj = pGifObjInfo->m_containerGifStuffObj.end();
		for ( itStuffObj = pGifObjInfo->m_containerGifStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
			pStuffObjPicGif = (*itStuffObj);
			if ( !pStuffObjPicGif->GetRectInWnd( m_pEditorRoot, rcGifStuffObjInWnd ) )
				continue;
			if ( !::IntersectRect( &rcIntersectDest, &rcViewInWnd, &rcGifStuffObjInWnd ) ) 
				continue;
			
			pStuffObjPicGif->Draw1Frame( m_pEditorRoot, pPicGifObj, pGifObjInfo->m_uCurFrameIndex, FALSE );
		}
	}
	
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
}

void HMEditorDrawGifEngine::_CheckIsNeedStartTriggerThread() {
	if ( m_mapGifPicId2Info.size() > 0 ) {
		if ( !m_hThreadDrawGifTrigger ) {
			DGTTPParam* pDGTTPParam = new DGTTPParam;
			DWORD dwThreadId;
			
			m_uFlag &= ~(DGFFLAG_EXITTHREAD);
			pDGTTPParam->m_pDrawGifEngine = this;
			m_hThreadDrawGifTrigger = ::CreateThread( NULL, 0, DrawGifTriggerThreadProc, (LPVOID)pDGTTPParam, 0, &dwThreadId );
		}
	}
}

void HMEditorDrawGifEngine::_CheckIsNeedStopTriggerThread() {
	if ( m_mapGifPicId2Info.size() == 0 ) {
		if ( !m_hThreadDrawGifTrigger ) 
			return;
		DWORD dwWait;

		m_uFlag |= DGFFLAG_EXITTHREAD;
		::SetEvent( m_hEventExitTriggerThread );
		dwWait = ::WaitForSingleObject( m_hThreadDrawGifTrigger, INFINITE );
		if ( dwWait == WAIT_OBJECT_0 ) {
			::CloseHandle( m_hThreadDrawGifTrigger );
			m_hThreadDrawGifTrigger = NULL;
		} else {
			assert( FALSE );
		}
		::ResetEvent( m_hEventExitTriggerThread );
	}
}

DWORD WINAPI HMEditorDrawGifEngine::DrawGifTriggerThreadProc( LPVOID lpParameter ) {
	DGTTPParam* pDGTTPParam = NULL;
	HMEditorDrawGifEngine* pEditorDrawGifEngine = NULL;
	HANDLE aryEvent[3];
	HANDLE aryEventInSleep[2];
	DWORD dwWait;
	gifpicid_container_type* pContainerGifNeedDraw = NULL;
	DWORD dwCurTime;
	DWORD dwTimeAfterDraw;
	unsigned int uNeedDrawCount;
	unsigned int uCurTriggerDelayMS;
	BOOL bIsWndMsgQueueFull = FALSE;
	
	pDGTTPParam = (DGTTPParam*)lpParameter;
	if ( !pDGTTPParam ) {
		assert( FALSE );
		return 0;
	}
	pEditorDrawGifEngine = ( HMEditorDrawGifEngine* )pDGTTPParam->m_pDrawGifEngine;
	delete pDGTTPParam;
	pDGTTPParam = NULL;
	//
	aryEvent[ 0 ] = pEditorDrawGifEngine->m_hEventCancelAccess;
	aryEvent[ 1 ] = pEditorDrawGifEngine->m_hEventExitTriggerThread;
	aryEvent[ 2 ] = pEditorDrawGifEngine->m_hEventAccessSafe;
	//
	aryEventInSleep[ 0 ] = pEditorDrawGifEngine->m_hEventCancelAccess;
	aryEventInSleep[ 1 ] = pEditorDrawGifEngine->m_hEventExitTriggerThread;
	
	while ( 1 )
	{
		dwWait = ::WaitForMultipleObjects( 3, aryEvent, FALSE, INFINITE );
		if ( dwWait == WAIT_OBJECT_0 ) {
			break; // m_hEventCancelAccess
		} else if ( dwWait == ( WAIT_OBJECT_0 + 1 ) ) {
			break; // m_hEventExitTriggerThread
		} else if ( dwWait != ( WAIT_OBJECT_0 + 2 ) ) {
			assert( FALSE );
			break;
		}	

		// occupy m_hEventAccessSafe Signal, so need set it back.
		CFuncPack fpkSetEvent( ::SetEvent, pEditorDrawGifEngine->m_hEventAccessSafe );
		if ( pEditorDrawGifEngine->m_uFlag & DGFFLAG_EXITTHREAD ) {
			break;
		}
		
		// query which gif object need draw.
		dwCurTime = ::GetTickCount();
		pContainerGifNeedDraw = new gifpicid_container_type();
		CFuncPack fpkDelContainerGifNeedDraw( gfnDelAnyObj< gifpicid_container_type >, pContainerGifNeedDraw );
		pContainerGifNeedDraw->clear();
		if ( !pEditorDrawGifEngine->_QueryPicGifNeedDraw( dwCurTime, pContainerGifNeedDraw ) ) {
			assert( FALSE );
		}
		
		// let's other operation can access HMEditorDrawGifEngine
		fpkSetEvent.Do();
		
		// draw gif
		if ( ::IsWindowVisible( pEditorDrawGifEngine->hWndDrawGif ) ) {
			
			// cancel delete pContainerGifNeedDraw operation.
			fpkDelContainerGifNeedDraw.Cancel();

			// save pContainerGifNeedDraw to need draw container.
			pEditorDrawGifEngine->_PushBackNeedDraw( pContainerGifNeedDraw );
			
			// let's the main thread to draw gif operation.
			bIsWndMsgQueueFull = FALSE;
			if ( !::PostMessage( pEditorDrawGifEngine->hWndDrawGif, WM_HMEDITOR_DRAWGIFTRIGGER, (WPARAM)(pEditorDrawGifEngine), (LPARAM)0 ) ) {
				// message queue is full. default the max limit is 10000.
				bIsWndMsgQueueFull = TRUE;
			}

			
			// check if need to wait a m_uTriggerDelayMS time.
			dwTimeAfterDraw = ::GetTickCount();
			if ( dwTimeAfterDraw < dwCurTime ) {
				assert( FALSE );
			} else {
				if ( dwTimeAfterDraw - dwCurTime > pEditorDrawGifEngine->m_uTriggerDelayMS ) 
					continue; // don't need wait delay time. because the time speed on draw gif operation is over delay time.
			}
		}
		
		// check if too much need draw, if so delay more time. reduce CPU payload.
		uNeedDrawCount = pEditorDrawGifEngine->_GetNeedDrawCount();
		if ( uNeedDrawCount >= 2 ) { // if need more than this value, let's HMEditorDrawGifEngine wait more time.
			uCurTriggerDelayMS = (uNeedDrawCount + 1 )*pEditorDrawGifEngine->m_uTriggerDelayMS;
		} else {
			uCurTriggerDelayMS = pEditorDrawGifEngine->m_uTriggerDelayMS;
		}
		//
		if ( bIsWndMsgQueueFull )
			uCurTriggerDelayMS = max( 1024, uCurTriggerDelayMS );

		dwWait = ::WaitForMultipleObjects( 2, aryEventInSleep, FALSE, uCurTriggerDelayMS );
		if ( dwWait == WAIT_OBJECT_0 ) {
			break;
		} else if ( dwWait == WAIT_OBJECT_0 + 1 ) {
			break;
		} else {
			// time's up. enter next loop.
		}
	}
	
	return 1;
}

unsigned int HMEditorDrawGifEngine::_GetNeedDrawCount() {
	DWORD dwWait;

	dwWait = ::WaitForSingleObject( m_hEventAccessNeedDrawContainer, INFINITE );
	CFuncPack fpkSetEvent( ::SetEvent, m_hEventAccessNeedDrawContainer );

	return m_containerNeedDraw.size();
}

BOOL HMEditorDrawGifEngine::_PushBackNeedDraw( gifpicid_container_type* pContainerPicGifNeedDraw ) {
	if ( !pContainerPicGifNeedDraw ) return FALSE;
	DWORD dwWait;

	dwWait = ::WaitForSingleObject( m_hEventAccessNeedDrawContainer, INFINITE );
	CFuncPack fpkSetEvent( ::SetEvent, m_hEventAccessNeedDrawContainer );
	
	m_containerNeedDraw.push_back( pContainerPicGifNeedDraw );
	return TRUE;
}

BOOL HMEditorDrawGifEngine::_PopFrontNeedDraw( gifpicid_container_type** ppContainerPicGifNeedDraw ) {
	if ( !ppContainerPicGifNeedDraw ) return FALSE;
	DWORD dwWait;

	dwWait = ::WaitForSingleObject( m_hEventAccessNeedDrawContainer, INFINITE );
	CFuncPack fpkSetEvent( ::SetEvent, m_hEventAccessNeedDrawContainer );
	if ( m_containerNeedDraw.size() == 0 )
		return FALSE;

	*ppContainerPicGifNeedDraw = m_containerNeedDraw[0];
	m_containerNeedDraw.pop_front();
	
	return TRUE;
}

void HMEditorDrawGifEngine::_ClearNeedDraw() {
	DWORD dwWait;

	dwWait = ::WaitForSingleObject( m_hEventAccessNeedDrawContainer, INFINITE );
	CFuncPack fpkSetEvent( ::SetEvent, m_hEventAccessNeedDrawContainer );
	needdraw_container_type::iterator itNeedDraw, iendNeedDraw;
	gifpicid_container_type* pContainerGifPicId = NULL;

	iendNeedDraw = m_containerNeedDraw.end();
	for ( itNeedDraw = m_containerNeedDraw.begin(); itNeedDraw!=iendNeedDraw; ++itNeedDraw ) {
		pContainerGifPicId = (*itNeedDraw);
		if ( pContainerGifPicId )
			delete pContainerGifPicId;
		pContainerGifPicId = NULL;
	}
	m_containerNeedDraw.clear();
}

BOOL HMEditorDrawGifEngine::_QueryPicGifNeedDraw( DWORD dwCurTime, gifpicid_container_type* pContainerPicGifNeedDraw ) {
	if ( !pContainerPicGifNeedDraw ) {
		assert( FALSE );
		return FALSE;
	}
	pContainerPicGifNeedDraw->clear();
	if ( m_mapGifPicId2Info.size() == 0 )
		return TRUE;
	gifpicid2info_map_type::iterator itGifPicId2Info, iendGifPicId2Info;
	GifObjInfo* pGifObjInfo = NULL;
	unsigned int uPrecision = m_uTriggerDelayMS/5;
	unsigned int uPicGifId;
	
	iendGifPicId2Info = m_mapGifPicId2Info.end();
	for ( itGifPicId2Info = m_mapGifPicId2Info.begin(); itGifPicId2Info!=iendGifPicId2Info; ++itGifPicId2Info ) {
		pGifObjInfo = itGifPicId2Info->second;
		
		if ( !pGifObjInfo 
			|| ( dwCurTime < pGifObjInfo->m_dwCurFrameTime )
			|| ( pGifObjInfo->m_uCurFrameIndex >= pGifObjInfo->m_containerFrameDelay.size() ) ) {
			assert( FALSE );
			continue;
		}
		if ( ( dwCurTime - pGifObjInfo->m_dwCurFrameTime + uPrecision ) >= pGifObjInfo->m_containerFrameDelay[ pGifObjInfo->m_uCurFrameIndex ] ) {
			uPicGifId = itGifPicId2Info->first;

			pGifObjInfo->m_dwCurFrameTime = dwCurTime;
			pGifObjInfo->m_uCurFrameIndex = (pGifObjInfo->m_uCurFrameIndex + 1) % pGifObjInfo->m_uFrameCount;
			pContainerPicGifNeedDraw->push_back( uPicGifId );
		}
	}

	return TRUE;
}

BOOL HMEditorDrawGifEngine::_AddStuffObjPicGif( CStuffObjPicGif* pStuffObjPicGif ) {
	if ( !pStuffObjPicGif ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uPicGifId;
	gifpicid2info_map_type::iterator itGifPicId2Info;
	GifObjInfo* pGifObjInfo = NULL;
	gifstuffobj_container_type* pGifStuffObjContainer = NULL;
	gifstuffobj_container_type::iterator itGifStuffObj, iendGifStuffObj;

	// get uPicGifId
	uPicGifId = pStuffObjPicGif->GetPicGifId();
	// pGifStuffObjContainer
	itGifPicId2Info = m_mapGifPicId2Info.find( uPicGifId );
	if ( itGifPicId2Info == m_mapGifPicId2Info.end() ) {
		pGifObjInfo = new GifObjInfo( uPicGifId );
		m_mapGifPicId2Info[ uPicGifId ] = pGifObjInfo;
	} else {
		pGifObjInfo = itGifPicId2Info->second;
	}
	if ( !pGifObjInfo ) {
		assert( FALSE );
		return FALSE;
	}
	pGifStuffObjContainer = &(pGifObjInfo->m_containerGifStuffObj);
	if ( !pGifStuffObjContainer ) {
		assert( FALSE );
		return FALSE;
	}
	//
	iendGifStuffObj = pGifStuffObjContainer->end();
	for ( itGifStuffObj = pGifStuffObjContainer->begin(); itGifStuffObj!=iendGifStuffObj; ++itGifStuffObj ) {
		if ( *itGifStuffObj == pStuffObjPicGif ) {
			assert( FALSE );
			return TRUE;
		}
	}
	pGifStuffObjContainer->push_back( pStuffObjPicGif );
	
	return TRUE;
}

BOOL HMEditorDrawGifEngine::_RemoveStuffObjPicGif( CStuffObjPicGif* pStuffObjPicGif ) {
	if ( !pStuffObjPicGif ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uPicGifId;
	gifpicid2info_map_type::iterator itGifPicId2Info;
	GifObjInfo* pGifObjInfo = NULL;
	gifstuffobj_container_type* pGifStuffObjContainer = NULL;
	gifstuffobj_container_type::iterator itGifStuffObj, iendGifStuffObj;
	
	// get uPicGifId
	uPicGifId = pStuffObjPicGif->GetPicGifId();
	// pGifStuffObjContainer
	itGifPicId2Info = m_mapGifPicId2Info.find( uPicGifId );
	if ( itGifPicId2Info == m_mapGifPicId2Info.end() ) {
		assert( FALSE );
		return TRUE;
	} else {
		pGifObjInfo = itGifPicId2Info->second;
		pGifStuffObjContainer = &(pGifObjInfo->m_containerGifStuffObj);
	}
	//
	iendGifStuffObj = pGifStuffObjContainer->end();
	for ( itGifStuffObj = pGifStuffObjContainer->begin(); itGifStuffObj < iendGifStuffObj; ++itGifStuffObj ) {
		if ( *itGifStuffObj == pStuffObjPicGif ) {
			pGifStuffObjContainer->erase( itGifStuffObj );
			break;
		}
	}
	// check
	if ( pGifStuffObjContainer->size() == 0 ) {
		delete pGifObjInfo;
		pGifObjInfo = NULL;
		m_mapGifPicId2Info.erase( uPicGifId );
	}
	
	return TRUE;
}

void HMEditorDrawGifEngine::_ClearAllGifInfo() {
	gifpicid2info_map_type::iterator itGifPicId2Info, iendGifPicId2Info;
	GifObjInfo* pGifObjInfo = NULL;
	gifstuffobj_container_type* pGifStuffObjContainer = NULL;
	
	iendGifPicId2Info = m_mapGifPicId2Info.end();
	for ( itGifPicId2Info = m_mapGifPicId2Info.begin(); itGifPicId2Info!=iendGifPicId2Info; ++itGifPicId2Info ) {
		pGifObjInfo = itGifPicId2Info->second;
		if ( !pGifObjInfo ) {
			assert( FALSE );
			continue;
		}		
		pGifStuffObjContainer = &( pGifObjInfo->m_containerGifStuffObj );
		pGifStuffObjContainer->clear();
		delete pGifObjInfo;
		pGifObjInfo = NULL;
	}
	m_mapGifPicId2Info.clear();
}

BOOL HMEditorDrawGifEngine::_SafeEnterFunc() {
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

void HMEditorDrawGifEngine::_SafeExitFunc() {
	::SetEvent( m_hEventAccessSafe );
}