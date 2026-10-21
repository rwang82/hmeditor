#ifndef __DATAEXPORTJSON_H__
#define __DATAEXPORTJSON_H__
#include "HMEditorDataExportBase.h"
#include "HMEditorDefs.h"
#include "Json/Json.h"
#include <deque>
#include <string>
//
#define DATAEXPORTJSON_SECTION_DESCRIPTION ("description")
#define DATAEXPORTJSON_SECTION_VERSION ("ver")
#define DATAEXPORTJSON_SECTION_DATAS ("datas")
#define DATAEXPORTJSON_SECTION_FONTS ("fonts")
#define DATAEXPORTJSON_SECTION_COLORS ("colors")
//
class HMEDITOR_API CDataExportJson : public HMEditorDataExportBase {
	typedef std::deque< LOGFONT > lfont_container_type;
	typedef std::deque< COLORREF > color_container_type;
public: 
	CDataExportJson( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot );
	virtual ~CDataExportJson();

	// interface
public:
	virtual void Visit( const StuffObjBase* pStuffObj );

public:
	void ToString( std::string& strDataExportJson );
	Json::Value& GetRootNode();
	Json::Value& GetDatasNode();
	BOOL pushbackFont( const LOGFONT& lFont, unsigned int& uFontIndex );
	BOOL pushbackColor( const COLORREF& clr, unsigned int& uClrIndex );
	BOOL GetFont( unsigned int uFontIndex, LOGFONT& lFont ) const;
	BOOL GetColor( unsigned int uClrIndex, COLORREF& clr ) const;

private:
	void _Init();
	BOOL _HasFont( const LOGFONT& lFont, unsigned int* puFontIndex ) const;
	BOOL _HasColor( const COLORREF& clr, unsigned int* puClrIndex ) const;
	BOOL _pushbackFont( const LOGFONT& lFont );
	BOOL _pushbackColor( const COLORREF& clr );
	
private:
	Json::Value m_valRoot;
	lfont_container_type m_containerLFont;
	color_container_type m_containerColor;
}; 

void HMEDITOR_API FillTStringToJsonNode( Json::Value& valNode, const TCHAR* szVal );
BOOL HMEDITOR_API FillTStringFromJsonNode( std::basic_string< TCHAR >& tstrVal, const Json::Value& valNode );
void HMEDITOR_API FillRGBToJsonNode( Json::Value& valNode, COLORREF clr );
BOOL HMEDITOR_API FillRGBFromJsonNode( COLORREF& clr, const Json::Value& valNode );
BOOL HMEDITOR_API FillLogFontFromJsonNode( LOGFONT& lFont, const Json::Value& jsonValFont );
BOOL HMEDITOR_API GetAllLogFont( const Json::Value& jsonRoot, std::deque< LOGFONT >& containerlFont );
BOOL HMEDITOR_API GetAllColor( const Json::Value& jsonRoot, std::deque< COLORREF >& containerColor );

#endif //__DATAEXPORTJSON_H__