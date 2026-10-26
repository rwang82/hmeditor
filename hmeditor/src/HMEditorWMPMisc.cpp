#include "stdafx.h"
#include "HMEditorWMPMisc.h"
#include "HMEditorRoot.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorView.h"
#include <assert.h>

HMEditorWMPMisc::HMEditorWMPMisc( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ) {
}

HMEditorWMPMisc::~HMEditorWMPMisc() {}

void HMEditorWMPMisc::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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

void HMEditorWMPMisc::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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
	//
	switch ( pWndMsg->m_message )
	{
	case WM_LBUTTONDOWN:
		{
			_On_WM_LBUTTONDOWN( pWndMsg );
		}
		break;
	case WM_LBUTTONUP:
		{
			_On_WM_LBUTTONUP( pWndMsg );
		}
		break;
	case WM_RBUTTONDOWN:
		{
			_On_WM_RBUTTONDOWN( pWndMsg );
		}
		break;
	case WM_KILLFOCUS:
		{
			_On_WM_KILLFOCUS( pWndMsg );
		}
		break;
	default:
		break;
	}
}

void HMEditorWMPMisc::_On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	::SetCapture( m_pEditorRoot->m_pEditorView->GetHWND() );
	::SetFocus( m_pEditorRoot->m_pEditorView->GetHWND() );
}

void HMEditorWMPMisc::_On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	::SetCapture( m_pEditorRoot->m_pEditorView->GetHWND() );
	::SetFocus( m_pEditorRoot->m_pEditorView->GetHWND() );
}

void HMEditorWMPMisc::_On_WM_LBUTTONUP( HMEditorWndMsg* pWndMsg ) {
	HWND hWndCaptureCur;

	hWndCaptureCur = ::GetCapture();
	if ( hWndCaptureCur == m_pEditorRoot->m_pEditorView->GetHWND() ) {
		::ReleaseCapture();
	}
}

void HMEditorWMPMisc::_On_WM_KILLFOCUS( HMEditorWndMsg* pWndMsg ) {
	HWND hWndCaptureCur;

	hWndCaptureCur = ::GetCapture();
	if ( hWndCaptureCur == m_pEditorRoot->m_pEditorView->GetHWND() ) {
		::ReleaseCapture();
	}
}

