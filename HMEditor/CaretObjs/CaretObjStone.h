#ifndef __CARETOBJSTONE_H__
#define __CARETOBJSTONE_H__
#include "CaretObjBase.h"

class CaretObjStone : public CaretObjBase {
public:
	enum ENUMSIDETYPE { ESIDETYPE_FORWARD = 0, ESIDETYPE_BACKWORD };
public:
	CaretObjStone( HMEditorRoot* pEditorRoot, unsigned int uXPosHitTest, unsigned int uStuffObjId, ENUMSIDETYPE eSide );
	virtual ~CaretObjStone();

public:
	virtual BOOL CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas );
	virtual BOOL GetInsertPoint( unsigned int& uStuffObjIndexInsertPoint );
	virtual BOOL GetBackPoint( unsigned int& uStuffObjIndex );
	virtual BOOL GetDeletePoint( unsigned int& uStuffObjIndex );
	virtual BOOL GetHitStuffObjId( unsigned int& uStuffObjId );
	virtual PosObjBase* CreatePosObj();

private:
	virtual BOOL _MoveStep( ENUMDIRECTIONTYPE eDirection );

private:
	
private:
	unsigned int m_uStuffObjId;
	ENUMSIDETYPE m_eSide;
};



#endif //__CARETOBJSTONE_H__