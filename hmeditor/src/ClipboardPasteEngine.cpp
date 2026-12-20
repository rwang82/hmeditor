#include "stdafx.h"
#include "ClipboardPasteEngine.h"
#include "HMEditorDataImportBase.h"
#include "HMEditorPickEngine.h"
#include "HMEditorController.h"
#include "HMEditorCaretEngine.h"
#include "CmdDeletePickedObjs.h"
#include "ClipBoardDataImportBuilderBase.h"
#include "CaretObjBase.h"
#include "funcpack.h"
#include <assert.h>

ClipBoardPasteEngine::ClipBoardPasteEngine() {
	
}

ClipBoardPasteEngine::~ClipBoardPasteEngine() {
	_ClearDataImportBuilder();
}

BOOL ClipBoardPasteEngine::DoPaste( HMEditorRoot* pEditorRoot ) {
	dataimportbuilder_container_type::iterator itDataImportBuilder, iendDataImportBuilder;
	ClipBoardDataImportBuilderBase* pDataImportBuilder = NULL;
	HMEditorDataImportBase* pDataImportBase = NULL;
	CaretObjBase* pCaretObjCur = NULL;
	PosObjBase* pPosObjCur = NULL;


	if ( !::OpenClipboard( NULL ) )
		return FALSE;
	CFuncPack fpkCloseClipboard( ::CloseClipboard );
	//
	iendDataImportBuilder = m_containerDataImportBuilder.end();
	for ( itDataImportBuilder = m_containerDataImportBuilder.begin(); itDataImportBuilder!=iendDataImportBuilder; ++itDataImportBuilder ) {
		pDataImportBuilder = (*itDataImportBuilder);
		if ( !pDataImportBuilder ) {
			assert( FALSE );
			continue;
		}
		if ( !_HasClipBoardFormat( pDataImportBuilder->GetClipboardFormat() ) )
			continue;
		if ( !pDataImportBuilder->CreateDataImportObj( pEditorRoot, &pDataImportBase ) )
			continue;
		if ( !pDataImportBase ) {
			assert( FALSE );
			continue;
		}
		CFuncPack fpkDelDataImportObj( gfnDelAnyObj< HMEditorDataImportBase >, pDataImportBase );
		if ( !pDataImportBase->CanImport2Editor() )
			continue;
		
		// delete all stuff object picked.
		if ( pEditorRoot->m_pEditorPickEngine->GetPickState() != HMEditorPickEngine::EPICKSTATE_INIT ) {
			if ( !pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( pEditorRoot ) ) {
				assert( FALSE );
				return FALSE;
			}
		}
		// get pPosObjCur.
		if ( !pCaretObjCur ) {
			pCaretObjCur = pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
			if ( !pCaretObjCur ) {
				// a host state error, not an internal invariant: paste with no caret
				// (e.g. right after ClearAllContent, before any click) - log and refuse
				TCHAR szMsg[ 160 ];
				_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("HMEditor: DoPaste refused - no current caret\n") );
				::OutputDebugString( szMsg );
				return FALSE;
			}
		}
		pPosObjCur = pCaretObjCur->CreatePosObj();
		CFuncPack fpkDelPosObj( gfnDelAnyObj< PosObjBase >, pPosObjCur );


		//
		if ( pDataImportBase->DoImport2Editor( pPosObjCur ) )
			return TRUE;
	}

	return FALSE;
}

BOOL ClipBoardPasteEngine::GetDataImportBuilder( unsigned int uClipBoardFmt, ClipBoardDataImportBuilderBase** ppDataImportBuilder ) {
	if ( !ppDataImportBuilder ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !_HasDataImportBuilder( uClipBoardFmt ) )
		return FALSE;
	dataimportbuilder_container_type::iterator itDataImportBuilder, iendDataImportBuilder;
	
	iendDataImportBuilder = m_containerDataImportBuilder.end();
	for ( itDataImportBuilder = m_containerDataImportBuilder.begin(); itDataImportBuilder!=iendDataImportBuilder; ++itDataImportBuilder ) {
		if ( (*itDataImportBuilder)->GetClipboardFormat() == uClipBoardFmt ) {
			*ppDataImportBuilder = (*itDataImportBuilder);
			return TRUE;
		}	
	}

	return FALSE;
}

BOOL ClipBoardPasteEngine::AddDataImportBuilder( ClipBoardDataImportBuilderBase* pDataImport ) {
	if ( !pDataImport ) {
		assert( FALSE );
		return FALSE;
	}
	if ( _HasDataImportBuilder( pDataImport->GetClipboardFormat() ) )
		return FALSE;
	//
	m_containerDataImportBuilder.push_back( pDataImport );
	return TRUE;
}

BOOL ClipBoardPasteEngine::_HasDataImportBuilder( unsigned int uClipBoardFmt ) {
	dataimportbuilder_container_type::iterator itDataImport, iendDataImport;
	ClipBoardDataImportBuilderBase* pDataImportBuilder = NULL;
	
	iendDataImport = m_containerDataImportBuilder.end();
	for ( itDataImport = m_containerDataImportBuilder.begin(); itDataImport!=iendDataImport; ++itDataImport ) {
		pDataImportBuilder = ( *itDataImport );
		if ( pDataImportBuilder->GetClipboardFormat() == uClipBoardFmt )
			return TRUE;
	}
	
	return FALSE;
}

BOOL ClipBoardPasteEngine::_HasClipBoardFormat( unsigned int uClipBoardFmt ) {
	unsigned int uCBFmtTmp;

	uCBFmtTmp = 0;
	while ( uCBFmtTmp = EnumClipboardFormats( uCBFmtTmp ) ) {
		if ( uCBFmtTmp == uClipBoardFmt )
			return TRUE;
	}
	
	return FALSE;
}

void ClipBoardPasteEngine::_ClearDataImportBuilder() {
	dataimportbuilder_container_type::iterator itDataImportBuilder, iendDataImportBuilder;
	ClipBoardDataImportBuilderBase* pDataImportBuilder = NULL;

	iendDataImportBuilder = m_containerDataImportBuilder.end();
	for ( itDataImportBuilder = m_containerDataImportBuilder.begin(); itDataImportBuilder!=iendDataImportBuilder; ++itDataImportBuilder ) {
		pDataImportBuilder = (*itDataImportBuilder);
		delete pDataImportBuilder;
		pDataImportBuilder = NULL;
	}
	m_containerDataImportBuilder.clear();
}