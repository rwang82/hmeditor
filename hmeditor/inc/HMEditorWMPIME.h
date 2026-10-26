#ifndef __HMEDITORWMPIME_H__
#define __HMEDITORWMPIME_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
struct HMEditorWndMsg;
//
class HMEditorWMPIME : public HMObserver {
public:
	HMEditorWMPIME( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorWMPIME();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

public:
	void MoveCandiateWindow2CaretPos( HWND hWndRecvInput );

private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
private:
	void _On_WM_IME_STARTCOMPOSITION( HMEditorWndMsg* pWndMsg );
	void _On_WM_IME_COMPOSITION( HMEditorWndMsg* pWndMsg );
	void _On_WM_IME_ENDCOMPOSITION( HMEditorWndMsg* pWndMsg );
	void _On_WM_IME_NOTIFY( HMEditorWndMsg* pWndMsg );
	void _On_WM_IME_REQUEST( HMEditorWndMsg* pWndMsg );
	
private:
	HMEditorRoot* m_pEditorRoot;
	unsigned int m_uFlag;
};


#endif //__HMEDITORWMPIME_H__