#ifndef __PICKENGINESTATEPICKSUCCESS_H__
#define __PICKENGINESTATEPICKSUCCESS_H__
#include "HMEditorPickEngine.h"

class CPickEngineStatePickSuccess : public PickEngineStateBase {
public:
	CPickEngineStatePickSuccess( HMEditorPickEngine* pEditorPickEngine );
	virtual ~CPickEngineStatePickSuccess();

public:
	virtual void On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	virtual void ReSet();

private:
	void _On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_LBUTTONUP( HMEditorWndMsg* pWndMsg );
	void _On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_MOUSEMOVE( HMEditorWndMsg* pWndMsg );
	void _On_WM_KILLFOCUS( HMEditorWndMsg* pWndMsg );
	void _On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg );

private:
	void _On_VK_A( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_LEFT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_RIGHT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_UP( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_DOWN( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_HOME( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_END( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );

private:
	void _HitTestPickEnd( HMEditorRoot* pEditorRoot, POINT ptInClient );
};

#endif //__PICKENGINESTATEPICKSUCCESS_H__