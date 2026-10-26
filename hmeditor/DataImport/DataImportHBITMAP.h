#ifndef __DATAIMPORTHBITMAP_H__
#define __DATAIMPORTHBITMAP_H__
#include "HMEditorDataImportBase.h"
#include <string>
#include "tchar.h"
//
class HMEditorRoot;
//
class HMEDITOR_API CDataImportHBITMAP : public HMEditorDataImportBase {
public:
	typedef std::basic_string< TCHAR > string_type;
public:
	CDataImportHBITMAP( HBITMAP hBitmap, HMEditorRoot* pEditorRoot );
	virtual ~CDataImportHBITMAP();
	
	// interface of HMEditorDataImportBase
public:
	virtual BOOL CanImport2Editor();
	virtual BOOL DoImport2Editor( const PosObjBase* pPosObjInsert );
	
private:
	static BOOL _SaveHBITMAP2File( HBITMAP hBitmap, const string_type& tstrPicFilePath );
	static int _GetEncoderClsid(const WCHAR* format, CLSID* pClsid);
	BOOL _CreateCachePicFilePath( string_type& tstrCachePicFilePath );

private:
	string_type m_tstrPicFilePath;
};

#endif //__DATAIMPORTHBITMAP_H__