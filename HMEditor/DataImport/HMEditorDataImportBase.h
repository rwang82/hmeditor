#ifndef __HMEDITORDATAIMPORTBASE_H__
#define __HMEDITORDATAIMPORTBASE_H__
#include "HMEditorDefs.h"
//
class HMEditorRoot;
class PosObjBase;
//
class HMEDITOR_API HMEditorDataImportBase {
public:
	HMEditorDataImportBase( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorDataImportBase();

public:
	virtual BOOL CanImport2Editor() = 0;
	virtual BOOL DoImport2Editor( const PosObjBase* pPosObjInsert ) = 0;

public:
	HMEditorRoot* GetHMEditorRoot() { return m_pEditorRoot; }

protected:
	HMEditorRoot* m_pEditorRoot;
};



#endif //__HMEDITORDATAIMPORTBASE_H__