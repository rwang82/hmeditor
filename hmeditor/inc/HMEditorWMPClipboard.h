#ifndef __HMEDITORWMPCLIPBOARD_H__
#define __HMEDITORWMPCLIPBOARD_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
namespace Json {
	class Value;
}
//
class HMEditorWMPClipBoard : public HMObserver {
public:
	HMEditorWMPClipBoard( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorWMPClipBoard();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg );
	void _On_KEYDOWN_C( HMEditorWndMsg* pWndMsg );
	void _On_KEYDOWN_V( HMEditorWndMsg* pWndMsg );
	void _On_KEYDOWN_X( HMEditorWndMsg* pWndMsg );

private:
	BOOL DelStuffObjsPicked();
	unsigned int GetDataCountFromDataExport( const Json::Value& valRootDataExportJson );

private:
	HMEditorRoot* m_pEditorRoot;
};



#endif //__HMEDITORWMPCLIPBOARD_H__