#ifndef __DATAIMPORTJSON_H__
#define __DATAIMPORTJSON_H__
#include "HMEditorDataImportBase.h"
#include "HMEditorDefs.h"
#include "Json/Json.h"
#include <deque>
#include <string.h>
#include <string>
#include <map>
//
class StuffObjBase;
class CDataImportJson;
//
typedef BOOL HMEDITOR_API (*fnCreateStuffObjType)( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson );
//
class HMEDITOR_API CDataImportJson : public HMEditorDataImportBase {
public:
	typedef std::map< std::string, fnCreateStuffObjType > stuffobjcreator_map_type;
public:
	CDataImportJson( const std::basic_string< char >& strDataJson, HMEditorRoot* pHMEditorRoot, BOOL bSetPickState = FALSE );
	virtual ~CDataImportJson();
	
public:
	virtual BOOL CanImport2Editor();
	virtual BOOL DoImport2Editor( const PosObjBase* pPosObjInsert );
	
public:
	BOOL RegStuffObjCreator( const std::string& strDataType, fnCreateStuffObjType pfnStuffObjCreator );
	BOOL GetLogFont( unsigned int ulFontIndex, LOGFONT& lFont );
	BOOL GetColor( unsigned int uColorIndex, COLORREF& clr );
	
private:
	void _Init( const std::basic_string< char >& strDataJson );
	BOOL _HasStuffObjCreator( const std::string& strDataType );
	fnCreateStuffObjType _GetStuffObjCreator( const std::string& strDataType );
	BOOL _GetAllLogFont( const Json::Value& jsonRoot, std::deque< LOGFONT >& containerlFont );
	BOOL _GetAllColor( const Json::Value& jsonRoot, std::deque< COLORREF >& containerColor );
	
protected:
	unsigned int m_uFlag;
	Json::Value m_valRoot;
	std::deque< LOGFONT > m_containerLogFont;
	std::deque< COLORREF > m_containerColor;
	stuffobjcreator_map_type m_mapType2Creator;
};


#endif //__DATAIMPORTJSON_H__