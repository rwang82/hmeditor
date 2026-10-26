#ifndef __HMEDITORWNDMSGSINK_H__
#define __HMEDITORWNDMSGSINK_H__
#include "WndMsgSinkBase.h"
#include "PatternObserver.h"
#include "HMEditorDefs.h"
//
struct HMEDITOR_API HMEditorWndMsg
{
	HMEditorWndMsg( HWND hWnd = 0, UINT message = 0, WPARAM wParam = 0, LPARAM lParam = 0 );
	~HMEditorWndMsg();
	HWND m_hWnd;
	UINT m_message;
	WPARAM m_wParam;
	LPARAM m_lParam;
	LRESULT m_lRes;
	BOOL m_bEatWndMsg;
};
//
class HMEditorWndMsgSink : public WndMsgSinkBase, public HMSubject{
public:
	HMEditorWndMsgSink();
	virtual ~HMEditorWndMsgSink();

	// interface of WndMsgSinkBase
public:
	virtual LRESULT OnWndMsg( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, BOOL* pbEatWndMsg );
	
};


#endif //__HMEDITORWNDMSGSINK_H__