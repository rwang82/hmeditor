#ifndef __CMDDELETESTUFFOBJ_H__
#define __CMDDELETESTUFFOBJ_H__
#include "HMEditorCmdBase.h"
#include "StuffObjBase.h"
//
class HMEditorRoot;

class CCmdDeleteStuffObj : public HMEditorCmdBase {
public:
	enum ENUMOPERATIONTYPE { EOPTYPE_BACK = 0, EOPTYPE_DELETE };

public:
	CCmdDeleteStuffObj( HMEditorRoot* pEditorRoot, unsigned int uStuffObjIndex, ENUMOPERATIONTYPE eOpType );
	virtual ~CCmdDeleteStuffObj();

	// interface of HMEditorCmdBase
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();

protected:
	HMEditorRoot* m_pEditorRoot;
	unsigned int m_uStuffObjIndex;
	StuffObjBase* m_pStuffObj;
	BOOL m_bExecute;
	ENUMOPERATIONTYPE m_eOpType;
};



#endif //__CMDDELETESTUFFOBJ_H__