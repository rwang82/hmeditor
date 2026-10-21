#ifndef __CLIPBOARDPASTEENGINE_H__
#define __CLIPBOARDPASTEENGINE_H__
#include <deque>
//
class HMEditorRoot;
class ClipBoardDataImportBuilderBase;
//
class ClipBoardPasteEngine {
public:
	typedef std::deque< ClipBoardDataImportBuilderBase* > dataimportbuilder_container_type;
public:
	ClipBoardPasteEngine();
	virtual ~ClipBoardPasteEngine();

public:
	BOOL DoPaste( HMEditorRoot* pEditorRoot );
	BOOL AddDataImportBuilder( ClipBoardDataImportBuilderBase* pDataImport );
	BOOL GetDataImportBuilder( unsigned int uClipBoardFmt, ClipBoardDataImportBuilderBase** ppDataImportBuilder );
	
private:
	BOOL _HasClipBoardFormat( unsigned int uClipBoardFmt );
	BOOL _HasDataImportBuilder( unsigned int uClipBoardFmt );
	void _ClearDataImportBuilder();

private:
	dataimportbuilder_container_type m_containerDataImportBuilder;
};


#endif //__CLIPBOARDPASTEENGINE_H__