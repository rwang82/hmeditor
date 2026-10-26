#ifndef __HMEDITORWMPCMD_H__
#define __HMEDITORWMPCMD_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
//
class HMEditorWMPCmd : public HMObserver{
public:
	HMEditorWMPCmd( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorWMPCmd();
	
	// interface
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg );

private:
	HMEditorRoot* m_pEditorRoot;
};

#endif //__HMEDITORWMPCMD_H__