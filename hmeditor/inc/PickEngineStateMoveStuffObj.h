#ifndef __PICKENGINESTATEMOVESTUFFOBJ_H__
#define __PICKENGINESTATEMOVESTUFFOBJ_H__
#include "HMEditorPickEngine.h"
#include <deque>

class CPickEngineStateMoveStuffObj : public PickEngineStateBase {
public:
	CPickEngineStateMoveStuffObj( HMEditorPickEngine* pEditorPickEngine );
	virtual ~CPickEngineStateMoveStuffObj();
	
public:
	virtual void On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	virtual void ReSet();
	
private:
	static BOOL SameStuffObjIds( const std::deque< unsigned int >& containerStuffObjIdsLHV, const std::deque< unsigned int >& containerStuffObjIdsRHV );

private:
	void _On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_LBUTTONUP( HMEditorWndMsg* pWndMsg );
	void _On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_MOUSEMOVE( HMEditorWndMsg* pWndMsg );
	void _On_WM_KILLFOCUS( HMEditorWndMsg* pWndMsg );
	
};



#endif //__PICKENGINESTATEMOVESTUFFOBJ_H__