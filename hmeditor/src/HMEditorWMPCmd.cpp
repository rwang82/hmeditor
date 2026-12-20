#include "stdafx.h"
#include "HMEditorWMPCmd.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorRoot.h"
#include "HMEditorController.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorFocusHive.h"
#include "HMEditorMisc.h"
#include <assert.h>
//
#define KEYDOWN_FLAG (0x8000)
//
HMEditorWMPCmd::HMEditorWMPCmd( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ) {

}

HMEditorWMPCmd::~HMEditorWMPCmd() {

}

void HMEditorWMPCmd::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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

void HMEditorWMPCmd::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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
	case WM_KEYDOWN:
		{
			_On_WM_KEYDOWN( pWndMsg );
		}
		break;
	default:
		break;
	}
}

void HMEditorWMPCmd::_On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !FOCUSHIVE_INSTANCE->IsIAmHere( EFOCUSTYPE_KEYBOARD, m_pEditorRoot ) )
		return; // i'm not the focus of keyboard.
	HWND hWnd;
	UINT message;
	DWORD wParam;
	DWORD lParam;

	hWnd = pWndMsg->m_hWnd;
	message = pWndMsg->m_message;
	wParam = pWndMsg->m_wParam;
	lParam = pWndMsg->m_lParam;

	switch ( wParam )
	{
	case 'Z':
		{
			SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
			if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
				m_pEditorRoot->m_pEditorController->UndoCmd();
			}
		}
		break;
	case 'Y': 
		{
			SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
			if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
				m_pEditorRoot->m_pEditorController->RedoCmd();
			}
		}
		break;
	default:
		break;
	}
}