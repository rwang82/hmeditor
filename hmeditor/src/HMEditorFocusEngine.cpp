#include "stdafx.h"
#include "HMEditorFocusEngine.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorMisc.h"
#include "HMEditorFocusHive.h"
#include <assert.h>

HMEditorFocusEngine::HMEditorFocusEngine( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ) {

}

HMEditorFocusEngine::~HMEditorFocusEngine() {

}

void HMEditorFocusEngine::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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

void HMEditorFocusEngine::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	HMEditorWndMsg* pWndMsg = NULL;

	pWndMsg = ( HMEditorWndMsg* )pEventParam;
	if ( !pWndMsg ) {
		assert( FALSE );
		return;
	}
	switch ( pWndMsg->m_message )
	{
	case WM_MOUSEMOVE:
		{
			_On_WM_MOUSEMOVE( pWndMsg );
		}
		break;
	case WM_LBUTTONDOWN:
		{
			_On_WM_LBUTTONDOWN( pWndMsg );
		}
		break;
	case WM_RBUTTONDOWN:
		{
			_On_WM_RBUTTONDOWN( pWndMsg );
		}
		break;
	case WM_SETFOCUS:
		{
			_On_WM_SETFOCUS( pWndMsg );
		}
		break;
	default:
		break;
	}
	
}

void HMEditorFocusEngine::_On_WM_SETFOCUS( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_SETFOCUS ) ) {
		assert( FALSE );
		return;
	}

	// may be need do something, let's editor get EFOCUSTYPE_KEYBOARD type focus, but now, none perfect solution i have now. 
}

void HMEditorFocusEngine::_On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_RBUTTONDOWN ) ) {
		assert( FALSE );
		return;
	}
	RECT rcViewInWnd;
	POINT ptInClient;

	ptInClient.x = GET_X_LPARAM(pWndMsg->m_lParam);
	ptInClient.y = GET_Y_LPARAM(pWndMsg->m_lParam);
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( ::PtInRect( &rcViewInWnd, ptInClient ) ) {
		FOCUSHIVE_INSTANCE->LetMeIn( EFOCUSTYPE_KEYBOARD, m_pEditorRoot );
	}
}

void HMEditorFocusEngine::_On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_LBUTTONDOWN ) ) {
		assert( FALSE );
		return;
	}
	RECT rcViewInWnd;
	POINT ptInClient;
	
	ptInClient.x = GET_X_LPARAM(pWndMsg->m_lParam);
	ptInClient.y = GET_Y_LPARAM(pWndMsg->m_lParam);
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( ::PtInRect( &rcViewInWnd, ptInClient ) ) {
		FOCUSHIVE_INSTANCE->LetMeIn( EFOCUSTYPE_KEYBOARD, m_pEditorRoot );
	}
}

void HMEditorFocusEngine::_On_WM_MOUSEMOVE( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_MOUSEMOVE ) ) {
		assert( FALSE );
		return;
	}
	RECT rcViewInWnd;
	POINT ptInClient;
	
	ptInClient.x = GET_X_LPARAM(pWndMsg->m_lParam);
	ptInClient.y = GET_Y_LPARAM(pWndMsg->m_lParam);
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( ::PtInRect( &rcViewInWnd, ptInClient ) ) {
		FOCUSHIVE_INSTANCE->LetMeIn( EFOCUSTYPE_WHEEL, m_pEditorRoot );
	} else {
		FOCUSHIVE_INSTANCE->LetMeOut( EFOCUSTYPE_WHEEL, m_pEditorRoot );
	}
}

