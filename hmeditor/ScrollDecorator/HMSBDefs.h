#ifndef __HMSBDEFS_H__
#define __HMSBDEFS_H__

struct HMSBWndMsg {
	HMSBWndMsg( HWND hWnd = 0, UINT message = 0, WPARAM wParam = 0, LPARAM lParam = 0 );
	~HMSBWndMsg();
	HWND m_hWnd;
	UINT m_message;
	WPARAM m_wParam;
	LPARAM m_lParam;
	LRESULT m_lRes;
	BOOL m_bEatWndMsg;
};


#endif //__HMSBDEFS_H__