#ifndef __HMEDITORWMPCURSOR_H__
#define __HMEDITORWMPCURSOR_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
//
class HMEditorWMPCursor : public HMObserver{
public:
	HMEditorWMPCursor( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorWMPCursor();

	// interface
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_WM_SETCURSOR( HMEditorWndMsg* pWndMsg );

private:
	HMEditorRoot* m_pEditorRoot;
	HCURSOR m_hCursorOld;
};


#endif //__HMEDITORWMPCURSOR_H__