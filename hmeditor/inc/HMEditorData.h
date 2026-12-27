#ifndef __HMEDITORDATA_H__
#define __HMEDITORDATA_H__
#include <deque>
#include "PatternObserver.h"
#include "StuffObjBase.h"

class HMEditorData : public HMSubject{
	friend class HMEditorLayoutEngine;
	friend class HMEditorCaretEngine;
public:
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	typedef std::deque< unsigned int > stuffobjid_container_type;
	typedef BOOL (*fnStuffObjEnumProcType)( const StuffObjBase* pStuffObj, void* pParam );

public:
	HMEditorData();
	virtual ~HMEditorData();
	
public:
	unsigned int GetStuffObjCount();
	StuffObjBase* GetStuffObj( unsigned int uIndex );
	BOOL GetStuffObjId( unsigned int uIndexBegin, unsigned int uIndexEnd, stuffobjid_container_type& containerStuffObjId );
	BOOL InsertStuffObj( unsigned int uIndex, StuffObjBase* pStuffObj );
	BOOL InsertStuffObjs( unsigned int uIndex, stuffobj_container_type& containerStuffObj );
	BOOL EraseStuffObj( unsigned int uIndex, StuffObjBase** ppStuffObj = NULL );
	BOOL EraseStuffObjs( const stuffobjid_container_type& containerStuffObjId, stuffobj_container_type& containerStuffObj );
	void DeleteAllStuffObj();
	void EnumAllStuffObj( fnStuffObjEnumProcType pfnEnumProc, void* pParam );
	BOOL GetStuffObjById( const stuffobjid_container_type& containerStuffObjId, stuffobj_container_type& containerStuffObj );
	BOOL GetStuffObjById( unsigned int uStuffObjId, StuffObjBase** ppStuffObj );
	BOOL GetStuffObjs( unsigned int uStuffObjIndex, unsigned int uStuffObjCount, stuffobj_container_type& containerStuffObj );
	BOOL GetAllBackwardStuffObj( unsigned int idStuffObjEnd, stuffobj_container_type& containerStuffObj );
	BOOL GetStuffObjIndex( unsigned int idStuffObj, unsigned int& uStuffObjIndex ) const;
	BOOL Get1stStuffObjIndex( const stuffobjid_container_type& containerStuffObjId, unsigned int& u1stStuffObjIndex ) const;
	BOOL GetAllStuffObj( stuffobj_container_type& containerStuffObj );
	// runtime insertability of one object, as opposed to the invariant checks
	// (NULL, already held by the document) the insert paths assert on: FALSE
	// for a picture whose file did not load. Commands ask this before they
	// touch the document; the insert paths refuse such an object, logging,
	// without an assert. Static and non-virtual: no object layout change.
	static BOOL IsStuffObjInsertable( const StuffObjBase* pStuffObj );

protected:
	BOOL _HasStuffObj( StuffObjBase* pStuffObj ) const;
	BOOL _GetStuffObjById( unsigned int uStuffObjId, StuffObjBase** ppStuffObj );
	BOOL _GetStuffObjById( const stuffobjid_container_type& containerStuffObjId, stuffobj_container_type& containerStuffObj );
	BOOL _GetStuffObjIndex( const StuffObjBase* pStuffObj, unsigned int& uStuffObjIndex ) const;
	BOOL _GetStuffObjIndex( unsigned int idStuffObj, unsigned int& uStuffObjIndex ) const;
	BOOL _GetStuffObjs( unsigned int uStuffObjIndex, unsigned int uStuffObjCount, stuffobj_container_type& containerStuffObj );
	BOOL _GetAllStuffObj( stuffobj_container_type& containerStuffObj );
	BOOL _GetAllBackwardStuffObj( unsigned int idStuffObjEnd, stuffobj_container_type& containerStuffObj );
	BOOL _InsertStuffObj( unsigned int uIndex, StuffObjBase* pStuffObj );
	BOOL _EraseStuffObj( unsigned int uIndex, StuffObjBase** ppStuffObj = NULL );
	void _DeleteAllStuffObj();
	BOOL _EraseStuffObjs( const stuffobjid_container_type& containerStuffObjId, stuffobj_container_type& containerStuffObj );

protected:
	stuffobj_container_type m_containerStuffObjs;
};


#endif //__HMEDITORDATA_H__