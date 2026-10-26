#ifndef __CMDDELETESTUFFOBJARRAY_H__
#define __CMDDELETESTUFFOBJARRAY_H__
#include "HMEditorCmdBase.h"
#include "StuffObjBase.h"
#include <deque>
//
class HMEditorRoot;
//
class CCmdDeleteStuffObjArray : public HMEditorCmdBase {
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
public:
	CCmdDeleteStuffObjArray( HMEditorRoot* pEditorRoot, unsigned int uStuffObjIndex, unsigned int uStuffObjCount );
	virtual ~CCmdDeleteStuffObjArray();
	
	// interface of HMEditorCmdBase
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();
	
private:
	BOOL _IsStuffObjsHere();
	void _ClearStuffObjs();

private:
	HMEditorRoot* m_pEditorRoot;
	unsigned int m_uStuffObjIndex;
	stuffobj_container_type m_containerStuffObj;
	unsigned int m_uFlag;
};






#endif //__CMDDELETESTUFFOBJARRAY_H__