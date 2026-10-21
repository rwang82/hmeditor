#ifndef __WNDMSGSINKBASE_H__
#define __WNDMSGSINKBASE_H__
#include "HMEditorDefs.h" 

class HMEDITOR_API WndMsgSinkBase {
public:
	WndMsgSinkBase(){};
	virtual ~WndMsgSinkBase(){};

	// interface
public:
	virtual LRESULT OnWndMsg( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, BOOL* pbEatWndMsg ) = 0;
};


#endif //__WNDMSGSINKBASE_H__