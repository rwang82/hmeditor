#ifndef __CMDDELETESTUFFOBJBYID_H__
#define __CMDDELETESTUFFOBJBYID_H__
#include "HMEditorCmdBase.h"
#include <deque>
//
class HMEditorRoot;
class StuffObjBase;
//
class CCmdDeleteStuffObjById : public HMEditorCmdBase {
public:
	typedef std::deque< unsigned int > stuffobjid_container_type;
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
public:
	CCmdDeleteStuffObjById( HMEditorRoot* pEditorRoot, const stuffobjid_container_type& containerStuffObjIdNeedDel );
	virtual ~CCmdDeleteStuffObjById();
	
	// interface of HMEditorCmdBase
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();

private:
	unsigned int m_uFlag;
	HMEditorRoot* m_pEditorRoot;
	stuffobjid_container_type m_containerStuffObjIdNeedDel;
	stuffobj_container_type m_containerStuffObjDel;
	unsigned int m_uStuffObjIndex1st;

};


#endif //__CMDDELETESTUFFOBJBYID_H__