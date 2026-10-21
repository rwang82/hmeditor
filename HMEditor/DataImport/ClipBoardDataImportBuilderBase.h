#ifndef __CLIPBOARDDATAIMPORTBUILDERBASE_H__
#define __CLIPBOARDDATAIMPORTBUILDERBASE_H__
//
class HMEditorDataImportBase;
class HMEditorRoot;
//
class ClipBoardDataImportBuilderBase {
public:
	ClipBoardDataImportBuilderBase();
	virtual ~ClipBoardDataImportBuilderBase();

public:
	virtual unsigned int GetClipboardFormat() = 0;
	virtual BOOL CreateDataImportObj( HMEditorRoot* pEditorRoot, HMEditorDataImportBase** ppHMEditorDataImport ) = 0;

};



#endif //__CLIPBOARDDATAIMPORTBUILDERBASE_H__