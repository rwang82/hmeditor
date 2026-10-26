#ifndef __HMSCROLLBARIMAGEADAPTORBASE_H__
#define __HMSCROLLBARIMAGEADAPTORBASE_H__
#include "HMEditorDefs.h"
//
class HMScrollBar;
//
class HMEDITOR_API HMScrollBarImageAdaptorBase {
public:
	typedef enum EBTNSTATETYPE { 
		EBTNSTATE_NOR = 0,
		EBTNSTATE_HOV,
		EBTNSTATE_PRE
	};

public:
	HMScrollBarImageAdaptorBase();
	virtual ~HMScrollBarImageAdaptorBase();

public:
	virtual void DrawScrollBar( HDC hDC, HMScrollBar* pScrollBar ) = 0;	
	virtual BOOL CalcWidthRaw( unsigned int& uWidthRaw ) = 0;
	virtual BOOL CalcBtnStartThick( unsigned int& uThick ) = 0;
	virtual BOOL CalcBtnEndThick( unsigned int& uThick ) = 0;

protected:
	void _GetBtnStartRect( RECT& rcBtnStart, HMScrollBar* pScrollBar );
	void _GetBtnEndRect( RECT& rcBtnEnd, HMScrollBar* pScrollBar );
	BOOL _GetBtnThumbRect( RECT& rcBtnThumb, HMScrollBar* pScrollBar );
	void _GetBkRect( RECT& rcBk, HMScrollBar* pScrollBar );
	EBTNSTATETYPE _GetBtnStartState( HMScrollBar* pScrollBar );
	EBTNSTATETYPE _GetBtnEndState( HMScrollBar* pScrollBar );
	EBTNSTATETYPE _GetBtnThumbState( HMScrollBar* pScrollBar );

};

#endif //__HMSCROLLBARIMAGEADAPTORBASE_H__