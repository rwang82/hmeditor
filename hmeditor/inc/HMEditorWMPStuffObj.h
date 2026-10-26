#ifndef __HMEDITORWMPSTUFFOBJ_H__
#define __HMEDITORWMPSTUFFOBJ_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
class StuffObjBase;
//
class HMEditorWMPStuffObj : public HMObserver {
public:
	HMEditorWMPStuffObj( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorWMPStuffObj();
	
	// interface
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	HMEditorRoot* m_pEditorRoot;
	StuffObjBase* m_pStuffObjLBtnDownHit;
};



#endif //__HMEDITORWMPSTUFFOBJ_H__