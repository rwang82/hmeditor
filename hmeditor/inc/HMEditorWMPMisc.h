#ifndef __HMEDITORWMPMISC_H__
#define __HMEDITORWMPMISC_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
//
class HMEditorWMPMisc : public HMObserver {
public:
	HMEditorWMPMisc( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorWMPMisc();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_LBUTTONUP( HMEditorWndMsg* pWndMsg );
	void _On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_KILLFOCUS( HMEditorWndMsg* pWndMsg );

private:
	HMEditorRoot* m_pEditorRoot;
};


#endif //__HMEDITORWMPMISC_H__