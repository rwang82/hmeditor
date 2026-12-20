#ifndef __HMEDITORCARETENGINE_H__
#define __HMEDITORCARETENGINE_H__
#include "PatternObserver.h"
#include <map>
//
class StuffObjBase;
class CaretObjBase;
class HMEditorRoot;
class HMEditorData;
class HMEditorView;
class HMEditorLayoutEngine;
class HMPhyCaret;
struct HMEditorWndMsg;
//
class HMEditorCaretEngine : public HMObserver, public HMSubject{
public:
	HMEditorCaretEngine( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorCaretEngine();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

public:
	CaretObjBase* GetCurCaretObj() { return m_pCurCaretPos; }
	void SetNewCaretPos( CaretObjBase* pNewCaretObj );
	void SetNewCaretPos( unsigned int uCLIndex, unsigned int uXPosHitTest );
	void EnterNeutralGear();
	void ExitNeutralGear();
	void UpdateCaretPos();
	void SetPhyCaretVisible( BOOL bShow );
	BOOL IsPhyCaretVisible();

public:
	static BOOL CreateCaretObj( HMEditorRoot* pEditorRoot, const POINT& ptInCanvas, CaretObjBase** ppCaretObj );
	static BOOL CreateCaretObj( HMEditorRoot* pEditorRoot, unsigned int uCLIndex, unsigned int uXPosHitTest, CaretObjBase** ppCaretObj );
	
private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORCANVAS_EVENT_CANVASSIZE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORDATA_EVENT_INSERT_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORPICKENGINE_EVENT_STATE_CHANGED( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_BEGIN( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_END( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORVIEW_EVENT_ATTACHWINDOW( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORCFGPARAM_EVENT_READONLY_CHANGE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg );
	void _On_WM_SETFOCUS( HMEditorWndMsg* pWndMsg );
	void _On_WM_KILLFOCUS( HMEditorWndMsg* pWndMsg );
	void _On_WM_HMEDITOR_PHYCARET_BLINK1FRAME( HMEditorWndMsg* pWndMsg );
	void _On_WM_HMEDITOR_PHYCARET_DRAW2ORIGIN( HMEditorWndMsg* pWndMsg );

	
private:
	void _On_VK_LEFT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_RIGHT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_UP( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_DOWN( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_HOME( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void _On_VK_END( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	
	// helper
private:
	void _ClearCurrentCaret();
	void _SetNewCaretPos( CaretObjBase* pNewCaretObj );
	void _UpdateCaretPos();
	// the one rule: the caret blinks for the keyboard focus holder only (FocusHive),
	// unless the host forced it off with SetPhyCaretVisible(FALSE)
	BOOL _IsPhyCaretWanted();
	BOOL _CaretPosCanvas2View( const POINT& ptCaretInCanvas, unsigned int uHeightInCanvas, POINT& ptCaretInWnd, unsigned int& uHeightInWnd );
	void _OnNavigationKeyDown( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	static BOOL _CreateCaretObjAtCanvasLineEnd( HMEditorRoot* pEditorRoot, unsigned int uCLIndex, unsigned int uXPosHitTest, CaretObjBase** ppCaretObj );
	static BOOL _CreateCaretObjOnStuffObj( HMEditorRoot* pEditorRoot, StuffObjBase* pStuffObj, unsigned int uCLIndex, unsigned int uXPosHitTest, CaretObjBase** ppCaretObj );

protected:
	HMEditorRoot* m_pEditorRoot;
	CaretObjBase* m_pCurCaretPos;
	HMPhyCaret* m_pPhyCaret;
	unsigned int m_uFlag;
	BOOL m_bPhyCaretForceHidden;   // SetPhyCaretVisible(FALSE): stays hidden even as the focus holder
	unsigned int m_uEnterNeutralCount;
};

#endif //__HMEDITORCARETENGINE_H__