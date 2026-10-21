#ifndef __CMDINSERTSTUFFOBJARRAYTOTXTSEG_H__
#define __CMDINSERTSTUFFOBJARRAYTOTXTSEG_H__
#include "HMEditorCmdBase.h"
#include "StuffObjBase.h"
#include "tchar.h"
#include <deque>
#include <string.h>
#include <string>
//
class HMEditorRoot;
class CStuffObjTxtSeg;
//
class CCmdInsertStuffObjArrayToTxtSeg : public HMEditorCmdBase{
public:
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	typedef std::basic_string< TCHAR > string_type;
public:
	CCmdInsertStuffObjArrayToTxtSeg( HMEditorRoot* pEditorRoot, unsigned int idStuffObjId, unsigned int uPoxCharIndex, StuffObjBase* const aryStuffObj[], unsigned int uStuffObjCount );
	virtual ~CCmdInsertStuffObjArrayToTxtSeg();

	// interface HMEditorCmdBase
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();
	
private:
	void _ClearAllInsertStuffObj();

private:
	HMEditorRoot* m_pEditorRoot;
	unsigned int m_uStuffObjIndex;
	CStuffObjTxtSeg* m_pStuffObjTxtSegOrigin;
	CStuffObjTxtSeg* m_pStuffObjFrontHalfPartTxtSeg;
	CStuffObjTxtSeg* m_pStuffObjBackHalfPartTxtSeg;
	unsigned int m_uPosCharIndex;
	stuffobj_container_type m_containerStuffObj;
	BOOL m_bExecute;
};



#endif //__CMDINSERTSTUFFOBJARRAYTOTXTSEG_H__