#ifndef __STUFFOBJATTRIBUTEBASE_H__
#define __STUFFOBJATTRIBUTEBASE_H__
#include "HMEditorDefs.h"

class HMEDITOR_API StuffObjAttributeBase {
public:
	StuffObjAttributeBase(){};
	virtual ~StuffObjAttributeBase(){};

public:
	virtual unsigned int GetType() const = 0;
	virtual StuffObjAttributeBase* Clone() const = 0;

};


#endif //__STUFFOBJATTRIBUTEBASE_H__