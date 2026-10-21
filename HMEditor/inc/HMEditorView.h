#ifndef __HMEDITORVIEW_H__
#define __HMEDITORVIEW_H__
#include "HMEditorCanvas.h"
#include "PatternObserver.h"
#include "HMEditorDefs.h"

class HMEditorData;
class StuffObjBase;
class HMEDITOR_API HMEditorView : public HMSubject{
public:
	HMEditorView();
	virtual ~HMEditorView();

public:
	void AttachWindow( HWND hWndAttached );
	HWND GetHWND() { return m_hWndAttached; };
	void Move( HMEditorData* pEditorData, int X, int Y, unsigned int uWidth, unsigned int uHeight, BOOL bRepaint = FALSE );
	// settle a pending (debounced) width-change relayout immediately, if any.
	// call this before querying canvas size / content height after Move().
	void FlushPendingLayout();
	// TRUE while a width-change relayout is being debounced (interactive resize in progress).
	BOOL IsWidthMoveDebouncing() { return m_bWidthMovePending; }
	void GetRect( RECT& rectView );
	void UpdateRect2DC( HDC hDC, const RECT& rectInWnd );
	HMEditorCanvas* GetCanvas() { return m_pEditorCanvas; };

private:
	// width-change debounce: full relayout is expensive, coalesce rapid moves (interactive resize)
	// into one HMEDITORVIEW_EVENT_MOVE notify with the final rect.
	static VOID CALLBACK _WidthMoveTimerProc( HWND hWnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime );
	void _FlushPendingWidthMove();

protected:
	HMEditorCanvas* m_pEditorCanvas;
	HWND m_hWndAttached;
	RECT m_rectViewInWnd;

	static const UINT WIDTHMOVE_DEBOUNCE_MS = 180;
	BOOL m_bWidthMovePending;
	BOOL m_bWidthMovePendingRepaint;
	RECT m_rcWidthMovePendingOld;
	UINT_PTR m_uWidthMoveTimerId;
};



#endif //__HMEDITORVIEW_H__