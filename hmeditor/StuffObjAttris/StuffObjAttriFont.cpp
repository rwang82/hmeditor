#include "stdafx.h"
#include "StuffObjAttriFont.h"
#include "FontDepository.h"

StuffObjAttriFont::StuffObjAttriFont( unsigned int uFontId ) 
: m_uFontId( uFontId ) {
	FONTDEPOSITORY_INSTANCE->AddFontRef( m_uFontId );
}

StuffObjAttriFont::~StuffObjAttriFont() {
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( m_uFontId );
}

StuffObjAttributeBase* StuffObjAttriFont::Clone() const {
	return new StuffObjAttriFont( m_uFontId );
}