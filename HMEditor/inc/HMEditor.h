#ifndef __HMEDITOR_H__
#define __HMEDITOR_H__
#include "HMEditorDefs.h" 
#include "WndMsgSinkBase.h"
#include "HMEditorGateway.h"
//
class HMEditorRoot;
class HMEditorGateway;
//
class HMEDITOR_API HMEditor{
public:
	HMEditor();
	virtual ~HMEditor();
	
public:
	WndMsgSinkBase* GetWndMsgSink();
	HMEditorGateway* GetGateway() { return m_pEditorGateway; }
	void AttachWindow( HWND hWnd );
	void Move( int X, int Y, unsigned int uWidth, unsigned int uHeight, BOOL bRepaint = FALSE );
	void GetRect( RECT& rect );
	void UpdateView( HDC hDC, const RECT& rectInWnd );
	void Update2Wnd();
	
protected:
	HMEditorRoot* m_pEditorRoot;
	HMEditorGateway* m_pEditorGateway;
};

// clear all cached picture objects (GDI+ images) held by the DLL.
// host app should call it after editors stop using pictures and BEFORE GdiplusShutdown,
// so no Gdiplus::Image survives past GDI+ shutdown.
HMEDITOR_API void HMEditorShutdown();


#endif //__HMEDITOR_H__