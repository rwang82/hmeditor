#ifndef __FONTFACTORY_H__
#define __FONTFACTORY_H__
#include <map>
#include "HMEditorDefs.h"

class HMEDITOR_API FontObject {
	friend class FontDepository;
public:
	~FontObject();
private:
	FontObject( const LOGFONT& lFont );

public:
	void GetLOGFONT( LOGFONT& lFont ) const;
	HFONT GetHFONT() const { return m_hFont; }

private:
	LOGFONT m_lFont;
	HFONT m_hFont;
};
//
struct FontInfo {
	FontInfo();
	~FontInfo();
	unsigned int m_uRefCount;
	FontObject* m_pFontObj;
};
//
class HMEDITOR_API FontDepository {
public:
	typedef unsigned int font_id_type;
	typedef std::map< font_id_type, FontInfo* > fontid2info_map_type;
public:
	~FontDepository();
private:
	FontDepository();

public:
	static FontDepository* GetInstance();
	// if you call CreateFontObj, you need call ReleaseFontRef to release resource.
	font_id_type CreateFontObj( const LOGFONT& lFont );
	// if you call GetFontObj, you need call ReleaseFontRef to release resource.
	const FontObject* GetFontObj( font_id_type idFont );
	// if you call AddFontRef, you need call ReleaseFontRef to release resource.
	void AddFontRef( font_id_type idFont );
	//
	void ReleaseFontRef( font_id_type idFont );
	BOOL HasFont( font_id_type idFont );
	unsigned int GetFontRefCount( font_id_type idFont );
	
private:
	void _ClearAllFontObj();
	BOOL _HasFont( const LOGFONT& lFont, font_id_type* pidFont = NULL );
	BOOL _HasFont( font_id_type idFont );
	BOOL _GetFontInfo( font_id_type idFont, FontInfo** ppFontInfo );
	font_id_type allocalId();
	
private:
	fontid2info_map_type m_mapFontId2Info;
};

#define FONTDEPOSITORY_INSTANCE (FontDepository::GetInstance())

#endif //__FONTFACTORY_H__