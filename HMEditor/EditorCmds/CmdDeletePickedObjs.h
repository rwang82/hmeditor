#ifndef __CMDDELETEPICKEDOBJS_H__
#define __CMDDELETEPICKEDOBJS_H__
#include "HMEditorCmdBase.h"
#include "StuffObjBase.h"
#include <deque>
//
class HMEditorRoot;
class PosObjBase;
class StuffObjBase;
//
class CCmdDeletePickedObjs : public HMEditorCmdBase {
public:
	typedef std::deque< unsigned int > stuffobjid_container_type;
	typedef std::deque< StuffObjBase* > stuffobj_container_type;

public:
	CCmdDeletePickedObjs( HMEditorRoot* pEditorRoot );
	virtual ~CCmdDeletePickedObjs();

	// interface of HMEditorCmdBase
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();

private:
	BOOL _TakeSnapshot();
	void _ClearAllStuffObjPicked();
	void _GetStuffObjIdNeedErase( stuffobjid_container_type& containerStuffObjIdPicked ) const ;
	BOOL _SetCaretAfterExecute();
	
protected:
	HMEditorRoot* m_pEditorRoot;
	BOOL m_bExecute;
	PosObjBase* m_pPosPickStart;
	PosObjBase* m_pPosPickEnd;
	stuffobj_container_type m_containerStuffObjPicked;
	unsigned int m_uStuffObjIndexPicked1st;
	StuffObjBase* m_pStuffObjUnPickForwardPart;
	StuffObjBase* m_pStuffObjUnPickBackwardPart;
	unsigned int m_uFlag;
};


#endif //__CMDDELETEPICKEDOBJS_H__