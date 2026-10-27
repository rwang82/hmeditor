#include "stdafx.h"
#include "FontDepository.h"
#include <assert.h>

static BOOL gfnIsSameLOGFONT( const LOGFONT& lhv, const LOGFONT& rhv );

FontObject::FontObject( const LOGFONT& lFont )
: m_lFont( lFont )
, m_hFont( NULL ) {
	m_hFont = ::CreateFontIndirect( &m_lFont );
}

FontObject::~FontObject() {
	if ( m_hFont ) {
		::DeleteObject( m_hFont );
		m_hFont = NULL;
	}
}

void FontObject::GetLOGFONT( LOGFONT& lFont ) const { 
	lFont = m_lFont;
	//lFont.lfCharSet = m_lFont.lfCharSet; 
	//lFont.lfClipPrecision = m_lFont.lfClipPrecision;
	//lFont.lfEscapement = m_lFont.lfEscapement;
	//_tcscpy_s( lFont.lfFaceName, m_lFont.lfFaceName );
	//lFont.lfHeight = m_lFont.lfHeight;
	//lFont.lfItalic = m_lFont.lfItalic;
	//lFont.lfOrientation = m_lFont.lfOrientation;
	//lFont.lfOutPrecision = m_lFont.lfOutPrecision;
	//lFont.lfPitchAndFamily = m_lFont.lfPitchAndFamily;
	//lFont.lfQuality = m_lFont.lfQuality;
	//lFont.lfStrikeOut = m_lFont.lfStrikeOut;
	//lFont.lfUnderline = m_lFont.lfUnderline;
	//lFont.lfWeight = m_lFont.lfWeight;
	//lFont.lfWidth = m_lFont.lfWidth;
};

//////////////////////////////////////////////////////////////////////////
FontInfo::FontInfo()
: m_uRefCount( 0 )
, m_pFontObj( NULL ) {

}
//
FontInfo::~FontInfo() {
	assert( m_uRefCount == 0 );
	assert( m_pFontObj == NULL );
	if ( m_pFontObj )
		delete m_pFontObj;
	m_pFontObj = NULL;
}
//////////////////////////////////////////////////////////////////////////
void FontDepository::AddFontRef( font_id_type idFont ) {
	assert( _HasFont( idFont ) );
	FontInfo* pFontInfo = NULL;

	if ( !_GetFontInfo( idFont, &pFontInfo ) ) {
		assert( FALSE );
		return;
	}
	++pFontInfo->m_uRefCount;
}
//
void FontDepository::ReleaseFontRef( font_id_type idFont ) {
	assert( _HasFont( idFont ) );
	FontInfo* pFontInfo = NULL;

	if( !_GetFontInfo( idFont, &pFontInfo ) ) {
		assert( FALSE );
		return;
	}
	if ( pFontInfo->m_uRefCount == 0 ) {
		assert( FALSE );
	} else {
		--pFontInfo->m_uRefCount;
	}
	// check if need destroy font.
	if ( pFontInfo->m_uRefCount == 0 ) {
		if ( pFontInfo->m_pFontObj )
			delete pFontInfo->m_pFontObj;
		pFontInfo->m_pFontObj = NULL;
		delete pFontInfo;
		pFontInfo = NULL;
		m_mapFontId2Info.erase( idFont );
	}
}	

const FontObject* FontDepository::GetFontObj( font_id_type idFont ) {
	assert( _HasFont( idFont ) );
	FontInfo* pFontInfo = NULL;
	
	if ( !_GetFontInfo( idFont, &pFontInfo ) ) {
		assert( FALSE );
		return NULL;
	}
	
	++pFontInfo->m_uRefCount;
	return pFontInfo->m_pFontObj;
}

BOOL FontDepository::_GetFontInfo( font_id_type idFont, FontInfo** ppFontInfo ) {
	if ( !ppFontInfo ) {
		assert( FALSE );
		return FALSE;
	}
	fontid2info_map_type::iterator itFontId2Info;

	itFontId2Info = m_mapFontId2Info.find( idFont );
	if ( itFontId2Info == m_mapFontId2Info.end() )
		return FALSE;
	
	*ppFontInfo = itFontId2Info->second;
	return TRUE;;
}

unsigned int FontDepository::GetFontRefCount( font_id_type idFont ) {
	FontInfo* pFontInfo = NULL;

	// a probe only: unlike GetFontObj this takes no reference
	if ( !_GetFontInfo( idFont, &pFontInfo ) )
		return 0;
	return pFontInfo->m_uRefCount;
}

FontDepository::font_id_type FontDepository::CreateFontObj( const LOGFONT& lFont ) {
	font_id_type idFont;
	FontObject* pNewFontObj = NULL;
	FontInfo* pFontInfo = NULL;

	if ( _HasFont( lFont, &idFont ) ) {
		_GetFontInfo( idFont, &pFontInfo );
		++pFontInfo->m_uRefCount;
		return idFont;
	} 

	pFontInfo = new FontInfo();
	pNewFontObj = new FontObject( lFont );
	idFont = allocalId();
	pFontInfo->m_pFontObj = pNewFontObj;
	pFontInfo->m_uRefCount = 1;
	//
	m_mapFontId2Info[ idFont ] = pFontInfo;
	return idFont;
}

BOOL gfnIsSameLOGFONT( const LOGFONT& lhv, const LOGFONT& rhv ) {
	return ( 0 == memcmp( &lhv, &rhv, sizeof(LOGFONT) ) );
}

BOOL FontDepository::HasFont( font_id_type idFont ) {
	return _HasFont( idFont );
}

BOOL FontDepository::_HasFont( font_id_type idFont ) {
	if ( m_mapFontId2Info.size() == 0 ) return FALSE;
	fontid2info_map_type::iterator itFontId2Info;

	itFontId2Info = m_mapFontId2Info.find( idFont );
	return ( itFontId2Info != m_mapFontId2Info.end() );
}

BOOL FontDepository::_HasFont( const LOGFONT& lFont, font_id_type* pidFont ) {
	fontid2info_map_type::reverse_iterator ritFontId2Info, riendFontId2Info;
	FontInfo* pFontInfo = NULL;
	LOGFONT lFontTmp;

	riendFontId2Info = m_mapFontId2Info.rend();
	for ( ritFontId2Info = m_mapFontId2Info.rbegin(); ritFontId2Info!=riendFontId2Info; ++ritFontId2Info ) {
		pFontInfo = ritFontId2Info->second;
		pFontInfo->m_pFontObj->GetLOGFONT( lFontTmp );
		if ( gfnIsSameLOGFONT( lFont, lFontTmp ) ) {
			if ( pidFont ) {
				*pidFont = ritFontId2Info->first;
			}
			return TRUE;
		}
	}
	
	return FALSE;
}

FontDepository* FontDepository::GetInstance() {
	static FontDepository s_instance;
	return &s_instance;
}

FontDepository::font_id_type FontDepository::allocalId() {
	static font_id_type s_uIdBase = 1;
	return ++s_uIdBase;
}

FontDepository::~FontDepository() {
	_ClearAllFontObj();
}

FontDepository::FontDepository() {}

void FontDepository::_ClearAllFontObj() {
	fontid2info_map_type::iterator itFontId2Info, iendFontId2Info;
	FontInfo* pFontInfo = NULL;
	
	iendFontId2Info = m_mapFontId2Info.end();
	for ( itFontId2Info = m_mapFontId2Info.begin(); itFontId2Info!=iendFontId2Info; ++itFontId2Info ) {
		pFontInfo = itFontId2Info->second;
		pFontInfo->m_uRefCount = 0;
		if ( pFontInfo->m_pFontObj )
			delete pFontInfo->m_pFontObj;
		pFontInfo->m_pFontObj = NULL;
		delete pFontInfo;
		pFontInfo = NULL;
	}
	m_mapFontId2Info.clear();
}
