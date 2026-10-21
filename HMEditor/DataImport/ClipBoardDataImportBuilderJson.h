#ifndef __CLIPBOARDDATAIMPORTBUILDERJSON_H__
#define __CLIPBOARDDATAIMPORTBUILDERJSON_H__
#include "ClipBoardDataImportBuilderBase.h"
#include "DataImportJson.h"
#include <deque>
#include <string>
#include <map>

class ClipBoardDataImportBuilderJson : public ClipBoardDataImportBuilderBase {
public:
	typedef std::map< std::string, fnCreateStuffObjType > stuffobjcreator_map_type;
public:
	ClipBoardDataImportBuilderJson();
	virtual ~ClipBoardDataImportBuilderJson();

public:
	virtual unsigned int GetClipboardFormat();
	virtual BOOL CreateDataImportObj( HMEditorRoot* pEditorRoot, HMEditorDataImportBase** ppHMEditorDataImport );
	
public:
	BOOL RegStuffObjCreator( const std::string& strDataType, fnCreateStuffObjType pfnStuffObjCreator );

private:
	void _Init();

private:
	unsigned int m_uFmtDataExportJson;
	stuffobjcreator_map_type m_mapType2Creator;
};



#endif //__CLIPBOARDDATAIMPORTBUILDERJSON_H__