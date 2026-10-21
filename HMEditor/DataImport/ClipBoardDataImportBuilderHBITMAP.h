#ifndef __CLIPBOARDDATAIMPORTBUILDERHBITMAP_H__
#define __CLIPBOARDDATAIMPORTBUILDERHBITMAP_H__
#include "ClipBoardDataImportBuilderBase.h"
#include "DataImportJson.h"

class ClipBoardDataImportBuilderHBITMAP : public ClipBoardDataImportBuilderBase {
public:
	ClipBoardDataImportBuilderHBITMAP();
	virtual ~ClipBoardDataImportBuilderHBITMAP();

	// interface of ClipBoardDataImportBuilderBase
public:
	virtual unsigned int GetClipboardFormat();
	virtual BOOL CreateDataImportObj( HMEditorRoot* pEditorRoot, HMEditorDataImportBase** ppHMEditorDataImport );
};

#endif //__CLIPBOARDDATAIMPORTBUILDERHBITMAP_H__