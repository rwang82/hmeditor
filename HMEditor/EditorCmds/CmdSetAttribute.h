#ifndef __CMDSETATTRIBUTE_H__
#define __CMDSETATTRIBUTE_H__
#include "HMEditorCmdBase.h"
#include "StuffObjBase.h"
//
class HMEditorRoot;
class PosObjBase;
class StuffObjAttributeBase;
//
class CCmdSetAttribute : public HMEditorCmdBase {
public:
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	typedef std::deque< StuffObjAttributeBase* > stuffobjattri_container_type;
	typedef std::deque< unsigned int > stuffobjid_container_type;
public:
	CCmdSetAttribute( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, const stuffobjattri_container_type& containerAttri, BOOL bSetPickState );
	virtual ~CCmdSetAttribute();
	
	// interface of HMEditorCmdBase
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();
	
private:
	BOOL _TakeSnapshot();
	void _GetStuffObjsNeedSetAttri( stuffobj_container_type& containerStuffObj );
	void _SetAttribute( stuffobj_container_type& containerStuffObj, const stuffobjattri_container_type& containerAttri );
	void _EraseOriginStuffObj();
	void _InsertForwardHalfPart();
	void _InsertBackwardHalfPart();
	void _InsertStuffObjsNewAttri();
	void _GetStuffObjsId( const stuffobj_container_type& containerStuffObj, stuffobjid_container_type& containerStuffObjId );
	void _InsertOriginStuffObj();
	void _EraseForwardHalfPart();
	void _EraseBackwardHalfPart();
	void _EraseStuffObjsNewAttri();
	void _ClearStuffObjOrigin();
	void _ClearStuffObjClone();
	void _SetPickStateForStuffObjOrigin();
	void _SetPickStateForStuffObjNewAttri();
	void _SetCaretToTailOfStuffObjsNewAttri();
	
private:
	unsigned int m_uFlag;
	HMEditorRoot* m_pEditorRoot;
	PosObjBase* m_pPosObjForward;
	PosObjBase* m_pPosObjBackward;
	PosObjBase* m_pPosObjPickForward;
	PosObjBase* m_pPosObjPickBackward;
	stuffobj_container_type m_containerStuffObjOriginal;
	StuffObjBase* m_pStuffObjForwardHalfPartClone;
	StuffObjBase* m_pStuffObjBackHalfPartClone;
	stuffobj_container_type m_containerStuffObjClone;
	stuffobjattri_container_type m_containerAttri;
	unsigned int m_uStuffObjInsert;
};

#endif //__CMDSETATTRIBUTE_H__