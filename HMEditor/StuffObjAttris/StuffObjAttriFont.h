#ifndef __STUFFOBJATTRIFONT_H__
#define __STUFFOBJATTRIFONT_H__
#include "StuffObjAttributeBase.h"

class HMEDITOR_API StuffObjAttriFont : public StuffObjAttributeBase {
public:
	StuffObjAttriFont( unsigned int uFontId );
	virtual ~StuffObjAttriFont();

	// interface of StuffObjAttributeBase
public:
	virtual unsigned int GetType() const { return STUFFOBJATTRIBUTETYPE_FONT; }
	virtual StuffObjAttributeBase* Clone() const;
	
public:
	unsigned int GetFontId() { return m_uFontId; }

private:
	unsigned int m_uFontId;
};


#endif //__STUFFOBJATTRIFONT_H__