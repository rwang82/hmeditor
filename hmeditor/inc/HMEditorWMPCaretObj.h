#ifndef __HMEDITORWMPCARETOBJ_H__
#define __HMEDITORWMPCARETOBJ_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
//
class HMEditorWMPCaretObj : public HMObserver {
public:
	HMEditorWMPCaretObj( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorWMPCaretObj();

	// interface
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
private:
	HMEditorRoot* m_pEditorRoot;
};



#endif //__HMEDITORWMPCARETOBJ_H__