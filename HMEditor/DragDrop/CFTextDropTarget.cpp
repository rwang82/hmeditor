#include "stdafx.h"
#include "CFTextDropTarget.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorCharConv.h"
#include "HMEditorFocusHive.h"
#include "PositionObj.h"
#include "HMEditorMisc.h"
#include "funcpack.h"
#include "memfuncpack.h"
#include <assert.h>
//
#define CFTDT_FLAG_NONE (0x00000000)
#define CFTDT_FLAG_ACCEPTDATA (0x00000001)
//
CCFTextDropTarget::CCFTextDropTarget()
: m_uFlag( CFTDT_FLAG_NONE ) {

}

CCFTextDropTarget::~CCFTextDropTarget() {

}

HRESULT CCFTextDropTarget::Drop( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent) {
	ATLTRACE( _T("CCFTextDropTarget::Drop\n") );
	if ( ( m_uFlag & CFTDT_FLAG_ACCEPTDATA ) != CFTDT_FLAG_ACCEPTDATA ) {
		return S_OK; //do nothing.
	}
	
	FORMATETC iFormat;
	STGMEDIUM iMedium;
	HRESULT hRes;
	BYTE *iMem = NULL;
	DWORD iLen;
	POINT ptInScreen;
	std::basic_string< TCHAR > tstrRawText;

	ZeroMemory(&iFormat, sizeof(FORMATETC));
	ZeroMemory(&iMedium, sizeof(STGMEDIUM));

	iFormat.cfFormat = CF_TEXT;
	iFormat.dwAspect = DVASPECT_CONTENT;
	iFormat.lindex = -1;
	iFormat.tymed = TYMED_HGLOBAL;

	hRes = pDataObject->GetData(&iFormat, &iMedium);
	if( FAILED(hRes) ) 
		return hRes;

	iMem = (BYTE *)::GlobalLock(iMedium.hGlobal);
	iLen = ::GlobalSize(iMedium.hGlobal);

	//
	ptInScreen.x = pMouseInScreen.x;
	ptInScreen.y = pMouseInScreen.y;
	CHMA2T _conv( (CHAR*)iMem );
	tstrRawText = (const TCHAR*)_conv;
	_InsertRawText( pEditorRoot, ptInScreen, tstrRawText );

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

HRESULT CCFTextDropTarget::DragEnter( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent) {
	ATLTRACE( _T("CCFTextDropTarget::DragEnter\n") );
	HRESULT hRes;
	FORMATETC fmtetc = { CF_TEXT, 0, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };

	hRes = pDataObject->QueryGetData(&fmtetc);
	if( hRes == S_OK ) {
		if ( (*pdwEffect) & DROPEFFECT_MOVE ) {
			*pdwEffect = ( MK_CONTROL & grfKeyState ) ? DROPEFFECT_COPY : DROPEFFECT_MOVE;	
		} else {
			*pdwEffect = DROPEFFECT_COPY;
		}
		*pbEatEvent = TRUE;
		m_uFlag |= CFTDT_FLAG_ACCEPTDATA;
		return S_OK;
	}

	m_uFlag &= ~CFTDT_FLAG_ACCEPTDATA;
	return hRes;
}

HRESULT CCFTextDropTarget::DragOver( HMEditorRoot* pEditorRoot, ULONG grfKeyState, POINTL pMouseInScreen, ULONG *pdwEffect, BOOL* pbEatEvent) {
	if ( (m_uFlag & CFTDT_FLAG_ACCEPTDATA) == CFTDT_FLAG_ACCEPTDATA ) {
		ATLTRACE( _T("CCFTextDropTarget::DragOver Accept Data!\n") );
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

HRESULT CCFTextDropTarget::DragLeave( HMEditorRoot* pEditorRoot, BOOL* pbEatEvent ) {

	return S_OK;
}

void CCFTextDropTarget::_InsertRawText( HMEditorRoot* pEditorRoot, POINT ptInScreen, const std::basic_string< TCHAR >& tstrRawText ) {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return;
	}
	POINT ptInClient;
	POINT ptInCanvas;
	PosObjBase* pPosObjInsert = NULL;
	unsigned int uFontId;
	COLORREF txtColor;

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
	//
	if ( !GetPosObjHitTestFont( pEditorRoot, pPosObjInsert, uFontId ) ) {
		assert( FALSE );
		return;
	}
	if ( !GetPosObjHitTestTextColor( pEditorRoot, pPosObjInsert, txtColor ) ) {
		assert( FALSE );
		return;
	}
	//
	if ( InsertRawTextT( pEditorRoot, pPosObjInsert, tstrRawText, uFontId, txtColor, TRUE ) ) {
		::SetFocus( pEditorRoot->m_pEditorView->GetHWND() );
		FOCUSHIVE_INSTANCE->LetMeIn( EFOCUSTYPE_KEYBOARD, pEditorRoot );
	}
}