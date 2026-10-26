#include "stdafx.h"
#include "HMEditorWMPCaretObj.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorCaretEngine.h"
#include "CaretObjBase.h"
#include <assert.h>

HMEditorWMPCaretObj::HMEditorWMPCaretObj( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ) {

}

HMEditorWMPCaretObj::~HMEditorWMPCaretObj() {

}

void HMEditorWMPCaretObj::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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

void HMEditorWMPCaretObj::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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

	CaretObjBase* pCaretObj = NULL; 
	pCaretObj = m_pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj(); 
	if ( pCaretObj ) { 
		long lOWMFlag = CARETOBJ_OWMFLAG_NONE; 
		pCaretObj->OnWndMsg( pWndMsg->m_hWnd, pWndMsg->m_message, pWndMsg->m_wParam, pWndMsg->m_lParam, &lOWMFlag ); 
		if ( lOWMFlag & CARETOBJ_OWMFLAG_EATWNDMSG ) {
			if ( pbContinue ) {
				*pbContinue = FALSE;
			}
			return; 
		} 
	} 

	return;

}