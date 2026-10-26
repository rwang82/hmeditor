#ifndef __CARETOBJBEGIN_H__
#define __CARETOBJBEGIN_H__
#include "CaretObjBase.h"

class CaretObjBegin : public CaretObjBase {
public:
	CaretObjBegin( HMEditorRoot* pEditorRoot, unsigned int uXPosHitTest ): CaretObjBase( pEditorRoot, uXPosHitTest ) {};
	virtual ~CaretObjBegin() {};

public:
	virtual BOOL CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas );
	virtual BOOL GetInsertPoint( unsigned int& uStuffObjIndexInsertPoint );
	virtual BOOL GetBackPoint( unsigned int& uStuffObjIndex );
	virtual BOOL GetDeletePoint( unsigned int& uStuffObjIndex );
	virtual BOOL GetHitStuffObjId( unsigned int& uStuffObjId );
	virtual PosObjBase* CreatePosObj();
private:
	virtual BOOL _MoveStep( ENUMDIRECTIONTYPE eDirection );
};


#endif //__CARETOBJBEGIN_H__