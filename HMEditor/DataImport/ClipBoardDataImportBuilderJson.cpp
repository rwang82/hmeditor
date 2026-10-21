#include "stdafx.h"
#include "ClipBoardDataImportBuilderJson.h"
#include "HMEditorDefs.h"
#include "HMEditorView.h"
#include "HMEditorCharConv.h"
#include "HMEditorMisc.h"
#include "StuffObjTxtSeg.h"
#include "StuffObjTab.h"
#include "StuffObjLineFeed.h"
#include "StuffObjPicGdiplus.h"
#include "StuffObjPicGif.h"
#include "FontDepository.h"
#include "DataImportJson.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include <string>
#include <assert.h>

ClipBoardDataImportBuilderJson::ClipBoardDataImportBuilderJson()
: m_uFmtDataExportJson( 0 ){
	m_uFmtDataExportJson = ::RegisterClipboardFormat( CF_NAME_HMEDITOR_DATAEXPORT_JSON );
	assert( m_uFmtDataExportJson != 0 );
	//
	_Init();
}

ClipBoardDataImportBuilderJson::~ClipBoardDataImportBuilderJson() {}

void ClipBoardDataImportBuilderJson::_Init() {
}

unsigned int ClipBoardDataImportBuilderJson::GetClipboardFormat() {
	return m_uFmtDataExportJson;
}

BOOL ClipBoardDataImportBuilderJson::CreateDataImportObj( HMEditorRoot* pEditorRoot, HMEditorDataImportBase** ppHMEditorDataImport ) {
	if ( !pEditorRoot || !ppHMEditorDataImport ) {
		assert( FALSE );
		return FALSE;
	}
	HANDLE hglData;
	std::string strDataExportJson;
	CDataImportJson* pDataImportJson = NULL;
	
	hglData = ::GetClipboardData( m_uFmtDataExportJson );
	if ( !hglData ) {
		return FALSE;
	}
	//
	strDataExportJson = (LPSTR)GlobalLock( hglData ); 
	CFuncPack fpkGlobalUnlock( ::GlobalUnlock, hglData );
	//
	pDataImportJson = new CDataImportJson( strDataExportJson, pEditorRoot );
	
	*ppHMEditorDataImport = pDataImportJson;
	return TRUE;
}
