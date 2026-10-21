#include "stdafx.h"
#include "ClipBoardDataImportBuilderHBITMAP.h"
#include "DataImportHBITMAP.h"

ClipBoardDataImportBuilderHBITMAP::ClipBoardDataImportBuilderHBITMAP() {

}

ClipBoardDataImportBuilderHBITMAP::~ClipBoardDataImportBuilderHBITMAP() {

}

unsigned int ClipBoardDataImportBuilderHBITMAP::GetClipboardFormat() {
	return CF_BITMAP;
}

BOOL ClipBoardDataImportBuilderHBITMAP::CreateDataImportObj( HMEditorRoot* pEditorRoot, HMEditorDataImportBase** ppHMEditorDataImport ) {
	HBITMAP hBitmap = NULL;

	hBitmap = (HBITMAP)::GetClipboardData(CF_BITMAP);
	if ( !hBitmap )
		return FALSE;
	
	*ppHMEditorDataImport = new CDataImportHBITMAP( hBitmap, pEditorRoot );
	return TRUE;
}