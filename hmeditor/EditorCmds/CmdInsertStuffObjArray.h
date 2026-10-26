#ifndef __CMDINSERTSTUFFOBJARRAY_H__
#define __CMDINSERTSTUFFOBJARRAY_H__
#include "HMEditorCmdBase.h"
#include "StuffObjBase.h"
#include <deque>
//
class HMEditorRoot;
//
class CCmdInsertStuffObjArray : public HMEditorCmdBase {
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
public:
	CCmdInsertStuffObjArray( HMEditorRoot* pEditorRoot, unsigned int uStuffObjIndex, StuffObjBase* const aryStuffObj[], unsigned int uStuffObjCount );
	virtual ~CCmdInsertStuffObjArray();

	// interface of HMEditorCmdBase
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();
	
private:
	void _ClearAllInsertStuffObj();

private:
	HMEditorRoot* m_pEditorRoot;
	unsigned int m_uStuffObjIndex;
	stuffobj_container_type m_containerStuffObj;
	BOOL m_bExecute;
};


#endif //__CMDINSERTSTUFFOBJARRAY_H__