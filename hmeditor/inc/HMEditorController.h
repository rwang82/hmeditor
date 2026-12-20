#ifndef __HMEDITORCONTROLLER_H__
#define __HMEDITORCONTROLLER_H__
#include <deque>
#include "PatternObserver.h"

class HMEditorCmdBase;
class HMEditorController : public HMObserver {
public:
	typedef std::deque< HMEditorCmdBase* > cmd_container_type;
	static const unsigned int MAX_CMD_CACHE_COUNT = 200;
public:
	HMEditorController();
	virtual ~HMEditorController();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

public:
	template< class cls_cmd_derive >
	BOOL ExecuteCmd();
	template< class cls_cmd_derive, typename cmd_param1_type >
	BOOL ExecuteCmd( cmd_param1_type& param1 );
	template< class cls_cmd_derive, typename cmd_param1_type, typename cmd_param2_type >
	BOOL ExecuteCmd( cmd_param1_type& param1, cmd_param2_type& param2 );
	template< class cls_cmd_derive, typename cmd_param1_type, typename cmd_param2_type, typename cmd_param3_type  >
	BOOL ExecuteCmd( cmd_param1_type& param1, cmd_param2_type& param2, cmd_param3_type& param3 );
	template< class cls_cmd_derive, typename cmd_param1_type, typename cmd_param2_type, typename cmd_param3_type, typename cmd_param4_type >
	BOOL ExecuteCmd( cmd_param1_type& param1, cmd_param2_type& param2, cmd_param3_type& param3, cmd_param4_type& param4 );
	template< class cls_cmd_derive, typename cmd_param1_type, typename cmd_param2_type, typename cmd_param3_type, typename cmd_param4_type, typename cmd_param5_type >
	BOOL ExecuteCmd( cmd_param1_type& param1, cmd_param2_type& param2, cmd_param3_type& param3, cmd_param4_type& param4, cmd_param5_type& param5 );
	BOOL UndoCmd();
	BOOL RedoCmd();
	void ClearCmdCache();
	unsigned int GetCanRedoCmdCount();
	unsigned int GetCanUndoCmdCount();
	
protected:
	BOOL _ExecuteCmd( HMEditorCmdBase* pEditorCmd );
	void _ClearUndoCmds();
	void _ClearExecuteCmds();
	void _On_HMEDITORCFGPARAM_EVENT_READONLY_CHANGE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

protected:
	cmd_container_type m_containerCmdsExecute;
	cmd_container_type m_containerCmdsUndo;
	BOOL m_bCacheEnabled;
};


template< class cls_cmd_derive >
BOOL HMEditorController::ExecuteCmd() {
	cls_cmd_derive* pEditorCmd = NULL;

	pEditorCmd = new cls_cmd_derive();
	if ( !_ExecuteCmd( pEditorCmd ) ) {
		delete pEditorCmd;
		pEditorCmd = NULL;
		return FALSE;
	}
	return TRUE;
}

template< class cls_cmd_derive, typename cmd_param1_type >
BOOL HMEditorController::ExecuteCmd( cmd_param1_type& param1 ) {
	cls_cmd_derive* pEditorCmd = NULL;

	pEditorCmd = new cls_cmd_derive( param1 );
	if ( !_ExecuteCmd( pEditorCmd ) ) {
		delete pEditorCmd;
		pEditorCmd = NULL;
		return FALSE;
	}
	return TRUE;
}

template< class cls_cmd_derive, typename cmd_param1_type, typename cmd_param2_type >
BOOL HMEditorController::ExecuteCmd( cmd_param1_type& param1, cmd_param2_type& param2 ) {
	cls_cmd_derive* pEditorCmd = NULL;

	pEditorCmd = new cls_cmd_derive( param1, param2 );
	if ( !_ExecuteCmd( pEditorCmd ) ) {
		delete pEditorCmd;
		pEditorCmd = NULL;
		return FALSE;
	}
	return TRUE;
}

template< class cls_cmd_derive, typename cmd_param1_type, typename cmd_param2_type, typename cmd_param3_type  >
BOOL HMEditorController::ExecuteCmd( cmd_param1_type& param1, cmd_param2_type& param2, cmd_param3_type& param3 ) {
	cls_cmd_derive* pEditorCmd = NULL;

	pEditorCmd = new cls_cmd_derive( param1, param2, param3 );
	if ( !_ExecuteCmd( pEditorCmd ) ) {
		delete pEditorCmd;
		pEditorCmd = NULL;
		return FALSE;
	}
	return TRUE;
}

template< class cls_cmd_derive, typename cmd_param1_type, typename cmd_param2_type, typename cmd_param3_type, typename cmd_param4_type >
BOOL HMEditorController::ExecuteCmd( cmd_param1_type& param1, cmd_param2_type& param2, cmd_param3_type& param3, cmd_param4_type& param4 ) {
	cls_cmd_derive* pEditorCmd = NULL;

	pEditorCmd = new cls_cmd_derive( param1, param2, param3, param4 );
	if ( !_ExecuteCmd( pEditorCmd ) ) {
		delete pEditorCmd;
		pEditorCmd = NULL;
		return FALSE;
	}
	return TRUE;
}

template< class cls_cmd_derive, typename cmd_param1_type, typename cmd_param2_type, typename cmd_param3_type, typename cmd_param4_type, typename cmd_param5_type >
BOOL HMEditorController::ExecuteCmd( cmd_param1_type& param1, cmd_param2_type& param2, cmd_param3_type& param3, cmd_param4_type& param4, cmd_param5_type& param5 ) {
	cls_cmd_derive* pEditorCmd = NULL;

	pEditorCmd = new cls_cmd_derive( param1, param2, param3, param4, param5 );
	if ( !_ExecuteCmd( pEditorCmd ) ) {
		delete pEditorCmd;
		pEditorCmd = NULL;
		return FALSE;
	}
	return TRUE;
}
#endif //__HMEDITORCONTROLLER_H__