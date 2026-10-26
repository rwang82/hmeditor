#ifndef __EDITORWNDMSGHOOK_H__
#define __EDITORWNDMSGHOOK_H__
#include "PatternObserver.h"
#include "HMEditorDefs.h"
#include <map>
//
struct HMEditorWndMsg;
//
typedef void HMEDITOR_API (*pfnWndMsgMonitorType)( HMEditorWndMsg* pWndMsg, void* pWMMParam );
#define WMMID_INVALID (0)
//
class EditorWndMsgHook : public HMObserver {
	struct WMMItem {
		pfnWndMsgMonitorType m_fnWMMProc;
		void* m_pWMMParam;
	};
	typedef unsigned int wmm_id_type;
	typedef std::map< wmm_id_type, WMMItem* > wmmid2item_map_type;

public:
	EditorWndMsgHook();
	virtual ~EditorWndMsgHook();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

public:
	wmm_id_type RegWMMItem( pfnWndMsgMonitorType pfnWndMsgMonitor, void* pWMMParam );
	void UnRegWMMItem( wmm_id_type idWMM );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
private:
	BOOL _HasRegWMMItem( wmm_id_type idWMM );
	void _ClearAllWMMItem();
	void _NotifyWndMsg( HMEditorWndMsg* pEditorWndMsg );

private:
	wmmid2item_map_type m_mapWMMId2Item;
	wmm_id_type m_idWMMBase;
};


#endif //__EDITORWNDMSGHOOK_H__