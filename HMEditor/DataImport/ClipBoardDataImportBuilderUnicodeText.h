#ifndef __CLIPBOARDDATAIMPORTBUILDERUNICODETEXT_H__
#define __CLIPBOARDDATAIMPORTBUILDERUNICODETEXT_H__
#include "ClipBoardDataImportBuilderBase.h"

class ClipBoardDataImportBuilderUnicodeText : public ClipBoardDataImportBuilderBase {
public:
	ClipBoardDataImportBuilderUnicodeText();
	virtual ~ClipBoardDataImportBuilderUnicodeText();

public:
	virtual unsigned int GetClipboardFormat();
	virtual BOOL CreateDataImportObj( HMEditorRoot* pEditorRoot, HMEditorDataImportBase** ppHMEditorDataImport );

};

#endif //__CLIPBOARDDATAIMPORTBUILDERUNICODETEXT_H__