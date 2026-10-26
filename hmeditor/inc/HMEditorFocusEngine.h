#ifndef __HMEDITORFOCUSENGINE_H__
#define __HMEDITORFOCUSENGINE_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
//
class HMEditorFocusEngine : public HMObserver{
public:
	HMEditorFocusEngine( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorFocusEngine();

	// interface
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
private:
	void _On_WM_MOUSEMOVE( HMEditorWndMsg* pWndMsg );
	void _On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_SETFOCUS( HMEditorWndMsg* pWndMsg );

private:
	HMEditorRoot* m_pEditorRoot;
};



#endif //__HMEDITORFOCUSENGINE_H__