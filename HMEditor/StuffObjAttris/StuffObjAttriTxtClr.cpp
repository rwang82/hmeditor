#include "stdafx.h"
#include "StuffObjAttriTxtClr.h"

StuffObjAttriTxtClr::StuffObjAttriTxtClr( COLORREF txtClr ) 
: m_txtClr( txtClr ) {

}

StuffObjAttriTxtClr::~StuffObjAttriTxtClr() {

}

StuffObjAttributeBase* StuffObjAttriTxtClr::Clone() const {
	return new StuffObjAttriTxtClr( m_txtClr );
}