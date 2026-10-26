#ifndef __HMEDITORDATAEXPORTBASE_H__
#define __HMEDITORDATAEXPORTBASE_H__
#include "HMEditorDefs.h"
//
class HMEditorRoot;
class PosObjBase;
class StuffObjBase;
//
class HMEDITOR_API HMEditorDataExportBase {
public:
	HMEditorDataExportBase( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot );
	virtual ~HMEditorDataExportBase();

	// interface
public:
	virtual void Visit( const StuffObjBase* pStuffObj ) = 0;

protected:
	BOOL _IsPosObjAvailable() const;

public:
	PosObjBase* m_pPosObjForward;
	PosObjBase* m_pPosObjBackward;
	HMEditorRoot* m_pEditorRoot;
};


#endif //__HMEDITORDATAEXPORTBASE_H__