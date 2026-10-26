#ifndef __HMEDITORWMPZOOMSCALE_H__
#define __HMEDITORWMPZOOMSCALE_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
//
class HMEditorWMPZoomScale : public HMObserver {
public:
	HMEditorWMPZoomScale( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorWMPZoomScale();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_WM_MOUSEWHEEL( HMEditorWndMsg* pWndMsg );

private:
	BOOL _IsDealMouseWheel();
	BOOL _IsOwnCaret();

private:
	HMEditorRoot* m_pEditorRoot;
};

#endif //__HMEDITORWMPZOOMSCALE_H__