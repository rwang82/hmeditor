#ifndef __HMSBSTATEPRESSBTNTHUMB_H__
#define __HMSBSTATEPRESSBTNTHUMB_H__
#include "HMScrollBar.h"
//
struct HMSBWndMsg;
//
class HMSBStatePressBtnThumb : public HMSBStateBase{
public:
	HMSBStatePressBtnThumb( HMScrollBar* pScrollBar );
	virtual ~HMSBStatePressBtnThumb();

	// interface of HMSBStateBase
public:
	virtual void OnWndMsg( HMSBWndMsg* pWndMsg );

private:
	void _On_WM_LBUTTONDOWN( HMSBWndMsg* pWndMsg );
	void _On_WM_LBUTTONUP( HMSBWndMsg* pWndMsg );
	void _On_WM_MOUSEMOVE( HMSBWndMsg* pWndMsg );
	void _On_WM_KILLFOCUS( HMSBWndMsg* pWndMsg );

private:
	int _CalcCurPos( POINT ptLBtnDown, POINT ptMouseCur, int nPosLBtnDown, int& nPosCurCalc );
};



#endif //__HMSBSTATEPRESSBTNTHUMB_H__