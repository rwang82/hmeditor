#ifndef __CARETOBJEND_H__
#define __CARETOBJEND_H__
#include "CaretObjBase.h"

class CaretObjEnd : public CaretObjBase {
public:
	CaretObjEnd( HMEditorRoot* pEditorRoot, unsigned int uXPosHitTest ) : CaretObjBase( pEditorRoot, uXPosHitTest ) {};
	virtual ~CaretObjEnd(){};

public:
	virtual BOOL CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas );
	virtual BOOL GetInsertPoint( unsigned int& uStuffObjIndexInsertPoint );
	virtual BOOL GetBackPoint( unsigned int& uStuffObjIndex );
	virtual BOOL GetDeletePoint( unsigned int& uStuffObjIndex );
	virtual BOOL GetHitStuffObjId( unsigned int& uStuffObjId );
private:
	virtual BOOL _MoveStep( ENUMDIRECTIONTYPE eDirection );

//private:
//	unsigned int _GetCanvasFontHeight( HMEditorCanvas* pEditorCanvas );
};



#endif //__CARETOBJEND_H__