#include "stdafx.h"
#include "HMEditorWMPZoomScale.h"
#include "HMEditorEventDefs.h"
#include "HMEditorRoot.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorFocusHive.h"
#include "HMEditorCfgParam.h"
#include "HMEditorMisc.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "funcpack.h"
#include "memfuncpack.h"
#include <assert.h>
#include "Winuser.h"
//
#define KEYDOWN_FLAG (0x8000)
//
HMEditorWMPZoomScale::HMEditorWMPZoomScale( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ){}

HMEditorWMPZoomScale::~HMEditorWMPZoomScale() {
}

void HMEditorWMPZoomScale::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORWNDMSGSINK_EVENT_MSG:
		{
			_On_HMEDITORWNDMSGSINK_EVENT_MSG( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void HMEditorWMPZoomScale::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	HMEditorWndMsg* pWndMsg = (HMEditorWndMsg*)pEventParam;
	if ( !pWndMsg ) return;

	switch ( pWndMsg->m_message )
	{
	case WM_MOUSEWHEEL:
		{	
			_On_WM_MOUSEWHEEL( pWndMsg );
		}
		break;
	default:
		break;
	}
		
	if ( pWndMsg->m_bEatWndMsg ) {
		if ( pbContinue )
			*pbContinue = FALSE;
	}

}

void HMEditorWMPZoomScale::_On_WM_MOUSEWHEEL( HMEditorWndMsg* pWndMsg ) {
	SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		if ( !_IsDealMouseWheel() )
			return;
		pWndMsg->m_bEatWndMsg = TRUE;
		int fwKeys;
		short zDelta;
		HMEditorCanvas* pEditorCanvas = NULL;

		pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
		pEditorCanvas->AddStopUpdate2ViewRefCount();
		
		fwKeys = GET_KEYSTATE_WPARAM( pWndMsg->m_wParam );
		zDelta = GET_WHEEL_DELTA_WPARAM( pWndMsg->m_wParam );

		if ( zDelta < 0 ) {
			m_pEditorRoot->m_pEditorCfgParam->ZoomOut();
		} else {
			m_pEditorRoot->m_pEditorCfgParam->ZoomIn();
		}

		pEditorCanvas->ReleaseStopUpdate2ViewRefCount();
		pEditorCanvas->UpdateCanvas2View();
		m_pEditorRoot->m_pEditorCaretEngine->UpdateCaretPos();
	}
}

BOOL HMEditorWMPZoomScale::_IsOwnCaret() {
	CaretObjBase* pCaretObjCur = NULL;
	pCaretObjCur = m_pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
	return ( pCaretObjCur != NULL );
}

BOOL HMEditorWMPZoomScale::_IsDealMouseWheel() {
	if ( FOCUSHIVE_INSTANCE->HasFocusOwner( EFOCUSTYPE_WHEEL ) ) {
		return FOCUSHIVE_INSTANCE->IsIAmHere( EFOCUSTYPE_WHEEL, m_pEditorRoot );
	} else {
		return _IsOwnCaret();
	}
	assert( FALSE );
	return FALSE;
}