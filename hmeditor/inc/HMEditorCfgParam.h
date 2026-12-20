#ifndef __HMEDITORCFGPARAM_H__
#define __HMEDITORCFGPARAM_H__
#include "PatternObserver.h" 
#include <string>
#include <map>
#include "tchar.h"
//
namespace Json {
	class Value;
};
class StuffObjBase;
class CDataImportJson;
typedef BOOL HMEDITOR_API (*fnCreateStuffObjType)( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson );
//
class HMEditorCfgParam : public HMSubject{
public:
	typedef std::basic_string< TCHAR > string_type;
	typedef std::map< std::string, fnCreateStuffObjType > stuffobjcreator_map_type;
public:
	HMEditorCfgParam();
	~HMEditorCfgParam();

public:
	COLORREF GetClrTxtSel() const { return m_clrTextSel; }
	COLORREF GetClrTxtSelBk() const { return m_clrTextSelBk; }
	COLORREF GetClrLineFeedSelBk() const { return m_clrLineFeedSelBk; }
	BOOL ZoomIn();
	BOOL ZoomOut();
	unsigned int GetZoomScale() const { return m_uZoomScale; };
	BOOL IsEnterNeedCtrl() const { return m_bEnterNeedCtrl; }
	void SetEnterNeedCtrl( BOOL bNeedCtrl ) { m_bEnterNeedCtrl = bNeedCtrl; }
	BOOL IsReadOnly() const { return m_bReadOnly; }
	void SetReadOnly( BOOL bReadOnly ) { m_bReadOnly = bReadOnly; }
	unsigned int GetTabStop() const { return m_uTabStop; }
	void GetCacheTmpDirPath( string_type& tstrCacheTmpDirPath );
	void SetCacheTmpDirPath( const string_type& tstrCacheTmpDirPath );
	BOOL RegStuffObjCreator( const std::string& strDataType, fnCreateStuffObjType pfnStuffObjCreator );
	void FillAllStuffObjCreator( CDataImportJson* pDataImportJson );
	
private:
	void _CreateCacheTmpDirPath( string_type& tstrCacheTmpDirPath );
	BOOL _HasStuffObjCreator( const std::string& strDataType );
	fnCreateStuffObjType _GetStuffObjCreator( const std::string& strDataType );
	void _Init();

private:
	COLORREF m_clrTextSel;
	COLORREF m_clrTextSelBk;
	COLORREF m_clrLineFeedSelBk;
	unsigned int m_uZoomScale;
	BOOL m_bEnterNeedCtrl;
	BOOL m_bReadOnly;
	unsigned int m_uTabStop;
	string_type m_tstrCacheTmpDirPath;
	stuffobjcreator_map_type m_mapType2Creator;
};



#endif //__HMEDITORCFGPARAM_H__