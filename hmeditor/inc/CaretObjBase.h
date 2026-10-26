#ifndef __CARETOBJBASE_H__
#define __CARETOBJBASE_H__
#include "HMEditorRoot.h"
#include "PositionObj.h"
//
#define CARETOBJ_OWMFLAG_NONE (0x00000000)
#define CARETOBJ_OWMFLAG_EATWNDMSG (0x00000001)
//
class CaretObjBase{
	friend class HMEditorCaretEngine;
public:
	enum ENUMDIRECTIONTYPE { EDIRECTION_FORWARD = 0, EDIRECTION_BACKWORD };

public:
	CaretObjBase( HMEditorRoot* pEditorRoot, unsigned int uXPosHitTest );
	virtual ~CaretObjBase();

public:
	virtual BOOL CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas ) = 0;
	virtual BOOL GetInsertPoint( unsigned int& uStuffObjIndex ) = 0;
	virtual BOOL GetBackPoint( unsigned int& uStuffObjIndex ) = 0;
	virtual BOOL GetDeletePoint( unsigned int& uStuffObjIndex ) = 0;
	virtual BOOL GetHitStuffObjId( unsigned int& uStuffObjId ) = 0;
	virtual PosObjBase* CreatePosObj() = 0;
	virtual void OnWndMsg( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag );
private:
	virtual BOOL _MoveStep( ENUMDIRECTIONTYPE eDirection ) = 0;

public:
	unsigned int GetXPosHitTest() { return m_uXPosHitTest; }
	void SetXPosHitTest( unsigned int uXPosHitTest ) { m_uXPosHitTest = uXPosHitTest; }

protected:
	HMEditorRoot* m_pEditorRoot;
	unsigned int m_uXPosHitTest;
};


#endif //__CARETOBJBASE_H__