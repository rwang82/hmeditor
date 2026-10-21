#include "stdafx.h"
#include "CFHMEditorJsonDropTarget.h"
#include "HMEditorDefs.h"
#include "HMEditorCharConv.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorMisc.h"
#include "HMEditorFocusHive.h"
#include "DataImportJson.h"
#include "funcpack.h"
#include "memfuncpack.h"
#include <assert.h>
#include <string>
//
#define CFHMEJDT_FLAG_NONE (0x00000000)
#define CFHMEJDT_FLAG_ACCEPTDATA (0x00000001)
//
CCFHMEditorJsonDropTarget::CCFHMEditorJsonDropTarget()
: m_uFlag( CFHMEJDT_FLAG_NONE )
, m_uFmtDataExportJson( 0 ) {
	m_uFmtDataExportJson = ::RegisterClipboardFormat( CF_NAME_HMEDITOR_DATAEXPORT_JSON );
	assert( m_uFmtDataExportJson != 0 );
}

CCFHMEditorJsonDropTarget::~CCFHMEditorJsonDropTarget() {

}

void CCFHMEditorJsonDropTarget::_InsertHMEditorJsonData( HMEditorRoot* pEditorRoot, POINT ptInScreen, const char* szHMEditorJsonData ) {
	if ( !pEditorRoot || !szHMEditorJsonData ) {
		assert( FALSE );
		return;
	}
	POINT ptInClient;
	POINT ptInCanvas;
	PosObjBase* pPosObjInsert = NULL;
	
	ptInClient = ptInScreen;
	if ( !::ScreenToClient( pEditorRoot->m_pEditorView->GetHWND(), &ptInClient ) ) {
		assert( FALSE );
		return;
	}
	// get ptInCanvas
	if ( !pEditorRoot->m_pEditorView->GetCanvas()->PointClient2Canvas( ptInClient, ptInCanvas ) ) {
		assert( FALSE );
		return;
	}
	// create pPosObjInsert
	if ( !pEditorRoot->m_pEditorLayoutEngine->CreatePosObj( ptInCanvas.x, ptInCanvas.y, &pPosObjInsert ) ) {
		assert( FALSE );
		return;
	}
	if ( !pPosObjInsert ) {
		assert( FALSE );
		return;
	}
	CFuncPack fpkDelPosObjInsert( gfnDelAnyObj< PosObjBase >, pPosObjInsert );

	CDataImportJson dataImportJson( (char*)szHMEditorJsonData, pEditorRoot, TRUE );
	if ( dataImportJson.CanImport2Editor() ) {
		//
		if ( dataImportJson.DoImport2Editor( pPosObjInsert ) ) {
			::SetFocus( pEditorRoot->m_pEditorView->GetHWND() );
			FOCUSHIVE_INSTANCE->LetMeIn( EFOCUSTYPE_KEYBOARD, pEditorRoot );
		}
	}

}

HRESULT CCFHMEditorJsonDropTarget::Drop( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent) {
	if ( ( m_uFlag & CFHMEJDT_FLAG_ACCEPTDATA ) != CFHMEJDT_FLAG_ACCEPTDATA ) {
		return S_OK; //do nothing.
	}
	FORMATETC iFormat;
	STGMEDIUM iMedium;
	HRESULT hRes;
	BYTE *iMem = NULL;
	DWORD iLen;
	POINT ptInScreen;

	ZeroMemory(&iFormat, sizeof(FORMATETC));
	ZeroMemory(&iMedium, sizeof(STGMEDIUM));

	iFormat.cfFormat = m_uFmtDataExportJson;
	iFormat.dwAspect = DVASPECT_CONTENT;
	iFormat.lindex = -1;
	iFormat.tymed = TYMED_HGLOBAL;

	hRes = pDataObject->GetData(&iFormat, &iMedium);
	if( FAILED(hRes) ) 
		return hRes;

	//
	ptInScreen.x = pMouseInScreen.x;
	ptInScreen.y = pMouseInScreen.y;
	iMem = (BYTE *)::GlobalLock(iMedium.hGlobal);
	iLen = ::GlobalSize(iMedium.hGlobal);
	//
	_InsertHMEditorJsonData( pEditorRoot, ptInScreen, (const char*)iMem );
	//
	::GlobalUnlock(iMedium.hGlobal);

	if(iMedium.pUnkForRelease != NULL)
	{
		iMedium.pUnkForRelease->Release();
	}

	if ( (*pdwEffect) & DROPEFFECT_MOVE ) {
		*pdwEffect = ( MK_CONTROL & grfKeyState ) ? DROPEFFECT_COPY : DROPEFFECT_MOVE;	
	} else {
		*pdwEffect = DROPEFFECT_COPY;
	}
	*pbEatEvent = TRUE;
	return S_OK;
}

HRESULT CCFHMEditorJsonDropTarget::DragEnter( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent) {
	HRESULT hRes;
	FORMATETC fmtetc = { m_uFmtDataExportJson, 0, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };

	hRes = pDataObject->QueryGetData(&fmtetc);
	if( hRes == S_OK ) {
		if ( (*pdwEffect) & DROPEFFECT_MOVE ) {
			*pdwEffect = ( MK_CONTROL & grfKeyState ) ? DROPEFFECT_COPY : DROPEFFECT_MOVE;	
		} else {
			*pdwEffect = DROPEFFECT_COPY;
		}
		*pbEatEvent = TRUE;
		m_uFlag |= CFHMEJDT_FLAG_ACCEPTDATA;
		return S_OK;
	}

	m_uFlag &= ~CFHMEJDT_FLAG_ACCEPTDATA;
	return hRes;
}

HRESULT CCFHMEditorJsonDropTarget::DragOver( HMEditorRoot* pEditorRoot, ULONG grfKeyState, POINTL pMouseInScreen, ULONG *pdwEffect, BOOL* pbEatEvent) {
	if ( (m_uFlag & CFHMEJDT_FLAG_ACCEPTDATA) == CFHMEJDT_FLAG_ACCEPTDATA ) {
		if ( (*pdwEffect) & DROPEFFECT_MOVE ) {
			*pdwEffect = ( MK_CONTROL & grfKeyState ) ? DROPEFFECT_COPY : DROPEFFECT_MOVE;	
		} else {
			*pdwEffect = DROPEFFECT_COPY;
		}
		*pbEatEvent = TRUE;
		return S_OK;
	}

	return S_OK;
}

HRESULT CCFHMEditorJsonDropTarget::DragLeave( HMEditorRoot* pEditorRoot, BOOL* pbEatEvent ) {
	
	return S_OK;
}
