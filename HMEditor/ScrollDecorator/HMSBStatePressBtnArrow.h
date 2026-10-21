#ifndef __HMSBSTATEPRESSBTNARROW_H__
#define __HMSBSTATEPRESSBTNARROW_H__
#include "HMScrollBar.h"
//
struct HMSBWndMsg;
//
class HMSBStatePressBtnArrow : public HMSBStateBase{
public:
	typedef enum _ENUMBTNARROWTYPE {
		EBTNARROW_START = 0,
		EBTNARROW_END,
	} ENUMBTNARROWTYPE;
public:
	HMSBStatePressBtnArrow( HMScrollBar* pScrollBar, ENUMBTNARROWTYPE eBtnArrowType );
	virtual ~HMSBStatePressBtnArrow();

	// interface of HMSBStateBase
public:
	virtual void OnWndMsg( HMSBWndMsg* pWndMsg );

private:
	void _On_WM_LBUTTONDOWN( HMSBWndMsg* pWndMsg );
	void _On_WM_LBUTTONUP( HMSBWndMsg* pWndMsg );
	void _On_WM_MOUSEMOVE( HMSBWndMsg* pWndMsg );
	void _On_WM_KILLFOCUS( HMSBWndMsg* pWndMsg );

protected:
	ENUMBTNARROWTYPE m_eBtnArrowType;
};



#endif //__HMSBSTATEPRESSBTNARROW_H__