#ifndef __DATAIMPORTRAWTEXTT_H__
#define __DATAIMPORTRAWTEXTT_H__
#include "HMEditorDataImportBase.h"
#include "HMEditorDefs.h"
#include "tchar.h"
#include <string>
#include <deque>
//
class StuffObjBase;
class HMEditorRoot;
//
class HMEDITOR_API CDataImportRawTextT : public HMEditorDataImportBase {
public:
	typedef std::basic_string< TCHAR > string_type;

public:
	CDataImportRawTextT( const string_type& tstrData, unsigned int uFontId, COLORREF txtClr, HMEditorRoot* pHMEditorRoot, BOOL bSetPickState = FALSE );
	virtual ~CDataImportRawTextT();

public:
	virtual BOOL CanImport2Editor();
	virtual BOOL DoImport2Editor( const PosObjBase* pPosObjInsert );

private:
	BOOL _RawData2MultiStuffObj( HMEditorRoot* pEditorRoot, const TCHAR* szRawData, unsigned int uFontId, COLORREF txtClr, std::deque< StuffObjBase* >& containerStuffObjs );
	BOOL _IsStartWithLineFeedT( const TCHAR* tszData, unsigned int uLenData );
	BOOL _IsStartWithTabT( const TCHAR* tszData, unsigned int uLenData );
	BOOL _IsStartWithLineFeedW( const WCHAR* wszData, unsigned int uLenData );
	BOOL _IsStartWithTabW( const WCHAR* wszData, unsigned int uLenData );
	BOOL _IsStartWithLineFeedA( const char* szData, unsigned int uLenData );
	BOOL _IsStartWithTabA( const char* szData, unsigned int uLenData );

private:
	string_type m_tstrData;
	unsigned int m_uFontId;
	COLORREF m_txtClr;
	unsigned int m_uFlag;
};


#endif //__DATAIMPORTRAWTEXTT_H__