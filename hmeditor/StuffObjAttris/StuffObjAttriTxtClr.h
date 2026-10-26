#ifndef __STUFFOBJATTRITXTCLR_H__
#define __STUFFOBJATTRITXTCLR_H__
#include "StuffObjAttributeBase.h"

class HMEDITOR_API StuffObjAttriTxtClr : public StuffObjAttributeBase {
public:
	StuffObjAttriTxtClr( COLORREF txtClr );
	virtual ~StuffObjAttriTxtClr();

	// interface of StuffObjAttributeBase
public:
	virtual unsigned int GetType() const { return STUFFOBJATTRIBUTETYPE_TEXT_COLOR; }
	virtual StuffObjAttributeBase* Clone() const;
	
public:
	COLORREF GetColor() const { return m_txtClr; }

private:
	COLORREF m_txtClr;
};

#endif //__STUFFOBJATTRITXTCLR_H__