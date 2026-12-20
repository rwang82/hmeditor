#include "stdafx.h"
#include "HMEditorController.h"
#include "HMEditorCmdBase.h"
#include "HMEditorEventDefs.h"
#include <assert.h>

HMEditorController::HMEditorController()
: m_bCacheEnabled( TRUE ) {
}

HMEditorController::~HMEditorController() {
	_ClearUndoCmds();
	_ClearExecuteCmds();
}

void HMEditorController::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORCFGPARAM_EVENT_READONLY_CHANGE:
		{
			_On_HMEDITORCFGPARAM_EVENT_READONLY_CHANGE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void HMEditorController::_On_HMEDITORCFGPARAM_EVENT_READONLY_CHANGE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORCFGPARAM_EVENT_READONLY_CHANGE ) {
		assert( FALSE );
		return;
	}
	// read-only: host-driven commands still execute (the append path) but are
	// used and discarded - a disabled input box has nothing to undo - and
	// whatever was cached before is dropped on entry
	m_bCacheEnabled = pEventParam ? FALSE : TRUE;
	if ( !m_bCacheEnabled )
		ClearCmdCache();
}

BOOL HMEditorController::_ExecuteCmd( HMEditorCmdBase* pEditorCmd ) {
	if ( !pEditorCmd->Execute() ) {
		pEditorCmd->Rollback();
		return FALSE;
	}

	if ( !m_bCacheEnabled ) {
		delete pEditorCmd;   // used and discarded: not cached while read-only
		return TRUE;
	}

	m_containerCmdsExecute.push_front( pEditorCmd );
	while ( m_containerCmdsExecute.size() > MAX_CMD_CACHE_COUNT ) {
		HMEditorCmdBase* pEditorCmdOldest = m_containerCmdsExecute.back();
		m_containerCmdsExecute.pop_back();
		delete pEditorCmdOldest;
	}
	_ClearUndoCmds();
	return TRUE;
}

void HMEditorController::ClearCmdCache() {
	cmd_container_type::iterator itCmd, iendCmd;
	HMEditorCmdBase* pEditorCmd = NULL;

	// clear m_containerCmdsExecute
	iendCmd = m_containerCmdsExecute.end();
	for ( itCmd = m_containerCmdsExecute.begin(); itCmd!=iendCmd; ++itCmd ) {
		pEditorCmd = *itCmd;
		delete pEditorCmd;
		pEditorCmd = NULL;
	}
	m_containerCmdsExecute.clear();

	// clear m_containerCmdsUndo
	iendCmd = m_containerCmdsUndo.end();
	for ( itCmd = m_containerCmdsUndo.begin(); itCmd!=iendCmd; ++itCmd ) {
		pEditorCmd = *itCmd;
		delete pEditorCmd;
		pEditorCmd = NULL;
	}
	m_containerCmdsUndo.clear();
}

unsigned int HMEditorController::GetCanRedoCmdCount() {
	return m_containerCmdsUndo.size();
}

unsigned int HMEditorController::GetCanUndoCmdCount() {
	return m_containerCmdsExecute.size();
}

BOOL HMEditorController::UndoCmd() {
	if ( m_containerCmdsExecute.size() == 0 )
		return FALSE;
	HMEditorCmdBase* pEditorCmd = NULL;

	pEditorCmd = *(m_containerCmdsExecute.begin());
	m_containerCmdsExecute.pop_front();
	if ( !pEditorCmd->Rollback() ) {
		delete pEditorCmd;
		pEditorCmd = NULL;
		return FALSE;
	}

	m_containerCmdsUndo.push_front( pEditorCmd );
	return TRUE;
}

BOOL HMEditorController::RedoCmd() {
	if ( m_containerCmdsUndo.size() == 0 )
		return FALSE;
	HMEditorCmdBase* pEditorCmd = NULL;
	
	pEditorCmd = *(m_containerCmdsUndo.begin());
	m_containerCmdsUndo.pop_front();
	if ( !pEditorCmd->Execute() ) {
		pEditorCmd->Rollback();
		delete pEditorCmd;
		pEditorCmd = NULL;
		return FALSE;
	}

	m_containerCmdsExecute.push_front( pEditorCmd );
	
	return TRUE;
}

void HMEditorController::_ClearUndoCmds() {
	cmd_container_type::iterator itCmd, iendCmd;
	HMEditorCmdBase* pEditorCmd = NULL;

	iendCmd = m_containerCmdsUndo.end();
	for ( itCmd = m_containerCmdsUndo.begin(); itCmd!=iendCmd; ++itCmd ) {
		pEditorCmd = *itCmd;
		delete pEditorCmd;
		pEditorCmd = NULL;
	}
	m_containerCmdsUndo.clear();
}

void HMEditorController::_ClearExecuteCmds() {
	cmd_container_type::iterator itCmd, iendCmd;
	HMEditorCmdBase* pEditorCmd = NULL;

	iendCmd = m_containerCmdsExecute.end();
	for ( itCmd = m_containerCmdsExecute.begin(); itCmd!=iendCmd; ++itCmd ) {
		pEditorCmd = *itCmd;
		delete pEditorCmd;
		pEditorCmd = NULL;
	}
	m_containerCmdsExecute.clear();
}