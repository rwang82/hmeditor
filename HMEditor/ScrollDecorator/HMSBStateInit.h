#ifndef __HMSBSTATEINIT_H__
#define __HMSBSTATEINIT_H__
#include "HMScrollBar.h"
//
struct HMSBWndMsg;
//
class HMSBStateInit : public HMSBStateBase{
public:
	HMSBStateInit( HMScrollBar* pScrollBar );
	virtual ~HMSBStateInit();

// interface of HMSBStateBase
public:
	virtual void OnWndMsg( HMSBWndMsg* pWndMsg );
	
private:
	void _On_WM_LBUTTONDOWN( HMSBWndMsg* pWndMsg );
	void _On_WM_LBUTTONUP( HMSBWndMsg* pWndMsg );
	void _On_WM_MOUSEMOVE( HMSBWndMsg* pWndMsg );
	void _On_WM_KILLFOCUS( HMSBWndMsg* pWndMsg );
	void _On_WM_SETCURSOR( HMSBWndMsg* pWndMsg );


};



#endif //__HMSBSTATEINIT_H__