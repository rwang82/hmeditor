#include "stdafx.h"
#include "DataExportJson.h"
#include "StuffObjBase.h"
#include "HMEditorCharConv.h"
#include "HMEditorMisc.h"
#include <assert.h>

CDataExportJson::CDataExportJson( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot )
: HMEditorDataExportBase( pPosObjBegin, pPosObjEnd, pEditorRoot ) {
	_Init();
}

CDataExportJson::~CDataExportJson() {
	
}

void CDataExportJson::Visit( const StuffObjBase* pStuffObj ) {
	if ( !pStuffObj )
		return;
	pStuffObj->Accept( this );
}

void CDataExportJson::_Init() {
	Json::Value valDescription;
	Json::Value valVersion;
	
	valDescription = "hmeditor_data_exchange_output_format";
	m_valRoot[ DATAEXPORTJSON_SECTION_DESCRIPTION ] = valDescription;
	//
	valVersion = "1.0.0.1";
	m_valRoot[ DATAEXPORTJSON_SECTION_VERSION ] = valVersion;
}

void CDataExportJson::ToString( std::string& strDataExportJson ) {
	Json::StyledWriter jsonWriter;

	strDataExportJson = jsonWriter.write( m_valRoot );
}

Json::Value& CDataExportJson::GetRootNode() {
	return m_valRoot;
}

Json::Value& CDataExportJson::GetDatasNode() {
	return m_valRoot[ DATAEXPORTJSON_SECTION_DATAS ];
}

BOOL CDataExportJson::pushbackFont( const LOGFONT& lFont, unsigned int& uFontIndex ) {
	if ( _HasFont( lFont, &uFontIndex ) )
		return TRUE;
	if ( !_pushbackFont( lFont ) )
		return FALSE;
	m_containerLFont.push_back( lFont );
	uFontIndex = m_containerLFont.size() - 1;
	return TRUE;
}

BOOL CDataExportJson::pushbackColor( const COLORREF& clr, unsigned int& uClrIndex ) {
	if ( _HasColor( clr, &uClrIndex ) )
		return TRUE;
	if ( !_pushbackColor( clr ) )
		return FALSE;
	m_containerColor.push_back( clr );
	uClrIndex = m_containerColor.size() - 1;
	return TRUE;
}

BOOL CDataExportJson::_pushbackFont( const LOGFONT& lFont ) {
	Json::Value& aryFonts = m_valRoot[ DATAEXPORTJSON_SECTION_FONTS ];
	Json::Value valFontNew;
	Json::Value valFaceName;
	
	valFontNew[ "lfCharSet" ] = (int)lFont.lfCharSet;
	valFontNew[ "lfClipPrecision" ] = (int)lFont.lfClipPrecision;
	valFontNew[ "lfEscapement" ] = (int)lFont.lfEscapement;
	FillTStringToJsonNode( valFaceName, lFont.lfFaceName );
	valFontNew[ "lfFaceName" ] = valFaceName;
	valFontNew[ "lfHeight" ] = (int)lFont.lfHeight;
	valFontNew[ "lfItalic" ] = (int)lFont.lfItalic;
	valFontNew[ "lfOrientation" ] = (int)lFont.lfOrientation;
	valFontNew[ "lfOutPrecision" ] = (int)lFont.lfOutPrecision;
	valFontNew[ "lfPitchAndFamily" ] = (int)lFont.lfPitchAndFamily;
	valFontNew[ "lfQuality" ] = (int)lFont.lfQuality;
	valFontNew[ "lfStrikeOut" ] = (int)lFont.lfStrikeOut;
	valFontNew[ "lfUnderline" ] = (int)lFont.lfUnderline;
	valFontNew[ "lfWeight" ] = (int)lFont.lfWeight;
	valFontNew[ "lfWidth" ] = (int)lFont.lfWidth;
	//
	aryFonts.append( valFontNew );
	return TRUE;
}

BOOL CDataExportJson::_pushbackColor( const COLORREF& clr ) {
	Json::Value& aryColors = m_valRoot[ DATAEXPORTJSON_SECTION_COLORS ];
	Json::Value valColorNew;

	FillRGBToJsonNode( valColorNew, clr );
	//
	aryColors.append( valColorNew );
	return TRUE;
}

BOOL CDataExportJson::_HasFont( const LOGFONT& lFont, unsigned int* puFontIndex ) const {
	lfont_container_type::const_iterator citFont, ciendFont;

	ciendFont = m_containerLFont.end();
	for ( citFont = m_containerLFont.begin(); citFont!=ciendFont; ++citFont ) {
		if ( IsSameFont( lFont, *citFont ) ) {
			if ( puFontIndex )
				*puFontIndex = citFont - m_containerLFont.begin();
			return TRUE;
		}
	}
	
	return FALSE;
}

BOOL CDataExportJson::_HasColor( const COLORREF& clr, unsigned int* puClrIndex ) const {
	color_container_type::const_iterator citColor, ciendColor;

	ciendColor = m_containerColor.end();
	for ( citColor = m_containerColor.begin(); citColor!=ciendColor; ++citColor ) {
		if ( *citColor == clr ) {
			if ( puClrIndex )
				*puClrIndex = citColor - m_containerColor.begin();
			return TRUE;
		}
	}

	return FALSE;
}

BOOL CDataExportJson::GetFont( unsigned int uFontIndex, LOGFONT& lFont ) const {
	if ( uFontIndex >= m_containerLFont.size() ) {
		assert( FALSE );
		return FALSE;
	}
	
	lFont = m_containerLFont[ uFontIndex ];
	return TRUE;
}

BOOL CDataExportJson::GetColor( unsigned int uClrIndex, COLORREF& clr ) const {
	if ( uClrIndex > m_containerColor.size() ) {
		assert( FALSE );
		return FALSE;
	}
	
	clr = m_containerColor[ uClrIndex ];
	return TRUE;
}

void FillTStringToJsonNode( Json::Value& valNode, const TCHAR* szVal ) {
	if ( !szVal )
		return;
#ifdef _UNICODE
	CHMW2UTF8 _conv( szVal );
#else 
	CHMA2UTF8 _conv( szVal );
#endif //_UNICODE

	valNode = (const char*)_conv;
}

BOOL FillTStringFromJsonNode( std::basic_string< TCHAR >& tstrVal, const Json::Value& valNode ) {
	std::string strRawData;

	strRawData = valNode.asString();
#ifdef _UNICODE
	CHMUTF82W _conv( strRawData.c_str() );
#else
	CHMUTF82A _conv( strRawData.c_str() );
#endif //

	tstrVal = (const TCHAR*)_conv;
	return TRUE;
}

void FillRGBToJsonNode( Json::Value& valNode, COLORREF clr ) {
	BYTE byteRed = GetRValue( clr );
	BYTE byteGreen = GetGValue( clr );
	BYTE byteBlue = GetBValue( clr );

	valNode["R"] = (int)byteRed;
	valNode["G"] = (int)byteGreen;
	valNode["B"] = (int)byteBlue;
}

BOOL FillRGBFromJsonNode( COLORREF& clr, const Json::Value& valNode ) {
	if ( !valNode[ "R" ].isInt() 
		|| !valNode[ "G" ].isInt() 
		|| !valNode[ "B" ].isInt() )
		return FALSE;

	int byteRed = valNode[ "R" ].asInt();
	int byteGreen = valNode[ "G" ].asInt();
	int byteBlue = valNode[ "B" ].asInt();

	clr = RGB( byteRed, byteGreen, byteBlue );
	return TRUE;
}

BOOL FillLogFontFromJsonNode( LOGFONT& lFont, const Json::Value& jsonValFont ) {
	std::basic_string< TCHAR > tstrFaceName;

	// deterministic tail: the font dedup is a whole-struct memcmp, so the
	// bytes past the face name must be zero like every memset-built font
	memset( &lFont, 0, sizeof(LOGFONT) );
	if ( !jsonValFont[ "lfCharSet" ].isInt() 
		|| !jsonValFont[ "lfClipPrecision" ].isInt()
		|| !jsonValFont[ "lfEscapement" ].isInt()
		|| !jsonValFont[ "lfFaceName" ].isString()
		|| !jsonValFont[ "lfHeight" ].isInt()
		|| !jsonValFont[ "lfItalic" ].isInt()
		|| !jsonValFont[ "lfOrientation" ].isInt()
		|| !jsonValFont[ "lfOutPrecision" ].isInt()
		|| !jsonValFont[ "lfPitchAndFamily" ].isInt()
		|| !jsonValFont[ "lfQuality" ].isInt()
		|| !jsonValFont[ "lfStrikeOut" ].isInt()
		|| !jsonValFont[ "lfUnderline" ].isInt()
		|| !jsonValFont[ "lfWeight" ].isInt()
		|| !jsonValFont[ "lfWidth" ].isInt() )
		return FALSE;
	if ( !FillTStringFromJsonNode( tstrFaceName, jsonValFont[ "lfFaceName" ] ) )
		return FALSE;

	lFont.lfCharSet = jsonValFont[ "lfCharSet" ].asInt();
	lFont.lfClipPrecision = jsonValFont[ "lfClipPrecision" ].asInt();
	lFont.lfEscapement = jsonValFont[ "lfEscapement" ].asInt();
	_tcscpy_s( lFont.lfFaceName, tstrFaceName.c_str() );
	lFont.lfHeight = jsonValFont[ "lfHeight" ].asInt();
	lFont.lfItalic = jsonValFont[ "lfItalic" ].asInt();
	lFont.lfOrientation = jsonValFont[ "lfOrientation" ].asInt();
	lFont.lfOutPrecision = jsonValFont[ "lfOutPrecision" ].asInt();
	lFont.lfPitchAndFamily = jsonValFont[ "lfPitchAndFamily" ].asInt();
	lFont.lfQuality = jsonValFont[ "lfQuality" ].asInt();
	lFont.lfStrikeOut = jsonValFont[ "lfStrikeOut" ].asInt();
	lFont.lfUnderline = jsonValFont[ "lfUnderline" ].asInt();
	lFont.lfWeight = jsonValFont[ "lfWeight" ].asInt();
	lFont.lfWidth = jsonValFont[ "lfWidth" ].asInt();
	
	return TRUE;
}

BOOL GetAllLogFont( const Json::Value& jsonRoot, std::deque< LOGFONT >& containerlFont ) {
	const Json::Value& aryValFonts = jsonRoot[ DATAEXPORTJSON_SECTION_FONTS ];
	LOGFONT lFontTmp;
	
	containerlFont.clear();
	for ( unsigned int uIndexFont = 0; uIndexFont<aryValFonts.size(); ++uIndexFont ) {
		const Json::Value& valFont = aryValFonts[ uIndexFont ];
		if ( !FillLogFontFromJsonNode( lFontTmp, valFont ) ) {
			containerlFont.clear();
			return FALSE;
		}
		containerlFont.push_back( lFontTmp );
	}

	return TRUE;
}

BOOL GetAllColor( const Json::Value& jsonRoot, std::deque< COLORREF >& containerColor ) {
	const Json::Value& aryValClrs = jsonRoot[ DATAEXPORTJSON_SECTION_COLORS ];
	COLORREF clrTmp;
	
	containerColor.clear();
	for ( unsigned int uIndexColor = 0; uIndexColor<aryValClrs.size(); ++uIndexColor ) {
		const Json::Value& valColor = aryValClrs[ uIndexColor ];
		if ( !FillRGBFromJsonNode( clrTmp, valColor ) ) {
			containerColor.clear();
			return FALSE;
		}
		containerColor.push_back( clrTmp );
	}

	return TRUE;
}