#ifndef __HMEDITORWMPKEYBOARDINPUT_H__
#define __HMEDITORWMPKEYBOARDINPUT_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
//
class HMEditorWMPKeyboardInput : public HMObserver {
public:
	HMEditorWMPKeyboardInput( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorWMPKeyboardInput();

	// interface
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_WM_CHAR( HMEditorWndMsg* pWndMsg );
	void _On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg );

private:
	void _On_VK_BACK( HMEditorWndMsg* pWndMsg );
	void _On_VK_DELETE( HMEditorWndMsg* pWndMsg );
	void _On_VK_RETURN( HMEditorWndMsg* pWndMsg );
	void _On_VK_TAB( HMEditorWndMsg* pWndMsg );
	void _On_VK_INSERT( HMEditorWndMsg* pWndMsg );

private:
	HMEditorRoot* m_pEditorRoot;
};




#endif //__HMEDITORWMPKEYBOARDINPUT_H__