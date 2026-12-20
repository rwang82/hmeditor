#include "stdafx.h"
#include "HMEditorDropTarget.h"
#include "CFDropTargetBase.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorPickEngine.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorCfgParam.h"
#include "PositionObj.h"
#include <assert.h>

HMEditorDropTarget::HMEditorDropTarget( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ) {

}

HMEditorDropTarget::~HMEditorDropTarget() {
	_DelAllCFDropTargets();
}

HRESULT HMEditorDropTarget::Drop( IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect) {
	ATLTRACE( _T("Enter HMEditorDropTarget::Drop\n") );
	HRESULT hRes;
	cfdroptarget_container_type::iterator itDropTarget, iendDropTarget;
	BOOL bEatEvent = FALSE;

	// read-only: refuse before touching the data object (a disabled input
	// box takes no drops, internal drags included)
	if ( m_pEditorRoot->m_pEditorCfgParam->IsReadOnly() ) {
		*pdwEffect = DROPEFFECT_NONE;
		return S_OK;
	}

	if ( m_pEditorRoot->m_pEditorPickEngine->IsInDragDropMode() ) {
		POINT ptInClient;
		POINT ptInCanvas;

		ptInClient.x = pMouseInScreen.x;
		ptInClient.y = pMouseInScreen.y;
		if ( !::ScreenToClient( m_pEditorRoot->m_pEditorView->GetHWND(), &ptInClient ) ) {
			*pdwEffect = DROPEFFECT_NONE;
			return S_OK;
		}
		if ( !m_pEditorRoot->m_pEditorView->GetCanvas()->PointClient2Canvas( ptInClient, ptInCanvas ) ) {
			*pdwEffect = DROPEFFECT_NONE;
			return S_OK;
		}
		if ( m_pEditorRoot->m_pEditorPickEngine->IsPointInPickDestrict( ptInCanvas ) ) {
			*pdwEffect = DROPEFFECT_NONE;
			return S_OK;
		} else {

		}
	}

	iendDropTarget = m_containerCFDropTargets.end();
	for ( itDropTarget = m_containerCFDropTargets.begin(); itDropTarget!=iendDropTarget; ++itDropTarget ) {
		hRes = (*itDropTarget)->Drop( m_pEditorRoot, pDataObject, grfKeyState, pMouseInScreen, pdwEffect, &bEatEvent );
		if ( bEatEvent ) {
			return hRes;
		}
	}
	
	*pdwEffect = DROPEFFECT_NONE;
	return S_OK;
}

HRESULT HMEditorDropTarget::DragEnter(IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect) {
	ATLTRACE( _T("Enter HMEditorDropTarget::DragEnter\n") );
	HRESULT hRes;
	cfdroptarget_container_type::iterator itDropTarget, iendDropTarget;
	BOOL bEatEvent = FALSE;
	BOOL bEatFlag = FALSE;
	HRESULT hResEat;
	ULONG dwEffectEat;

	// read-only: refuse before touching the data object (a disabled input
	// box takes no drops, internal drags included)
	if ( m_pEditorRoot->m_pEditorCfgParam->IsReadOnly() ) {
		*pdwEffect = DROPEFFECT_NONE;
		return S_OK;
	}

	iendDropTarget = m_containerCFDropTargets.end();
	for ( itDropTarget = m_containerCFDropTargets.begin(); itDropTarget!=iendDropTarget; ++itDropTarget ) {
		hRes = (*itDropTarget)->DragEnter( m_pEditorRoot, pDataObject, grfKeyState, pMouseInScreen, pdwEffect, &bEatEvent );
		if ( !bEatFlag && bEatEvent ) {
			hResEat = hRes;
			dwEffectEat = *pdwEffect;
			bEatFlag = TRUE;
		}
		//if ( bEatEvent )
		//	return hRes;
	}
	
	if ( m_pEditorRoot->m_pEditorPickEngine->IsInDragDropMode() ) {
		POINT ptInClient;
		POINT ptInCanvas;

		ptInClient.x = pMouseInScreen.x;
		ptInClient.y = pMouseInScreen.y;
		if ( !::ScreenToClient( m_pEditorRoot->m_pEditorView->GetHWND(), &ptInClient ) ) {
			*pdwEffect = DROPEFFECT_NONE;
			return S_OK;
		}
		if ( !m_pEditorRoot->m_pEditorView->GetCanvas()->PointClient2Canvas( ptInClient, ptInCanvas ) ) {
			*pdwEffect = DROPEFFECT_NONE;
			return S_OK;
		}
		if ( m_pEditorRoot->m_pEditorPickEngine->IsPointInPickDestrict( ptInCanvas ) ) {
			*pdwEffect = DROPEFFECT_NONE;
			return S_OK;
		} else {

		}
	}

	if ( bEatFlag ) {
		*pdwEffect = dwEffectEat;
		return hResEat;
	}

	*pdwEffect = DROPEFFECT_NONE;
	return S_OK;
}

HRESULT HMEditorDropTarget::DragOver(ULONG grfKeyState, POINTL pMouseInScreen, ULONG *pdwEffect) {
	ATLTRACE( _T("Enter HMEditorDropTarget::DragOver\n") );
	HRESULT hRes;
	cfdroptarget_container_type::iterator itDropTarget, iendDropTarget;
	BOOL bEatEvent = FALSE;

	// read-only: refuse before touching the data object (a disabled input
	// box takes no drops, internal drags included)
	if ( m_pEditorRoot->m_pEditorCfgParam->IsReadOnly() ) {
		*pdwEffect = DROPEFFECT_NONE;
		return S_OK;
	}

	if ( m_pEditorRoot->m_pEditorPickEngine->IsInDragDropMode() ) {
		POINT ptInClient;
		POINT ptInCanvas;
		
		ptInClient.x = pMouseInScreen.x;
		ptInClient.y = pMouseInScreen.y;
		if ( !::ScreenToClient( m_pEditorRoot->m_pEditorView->GetHWND(), &ptInClient ) ) {
			*pdwEffect = DROPEFFECT_NONE;
			return S_OK;
		}
		if ( !m_pEditorRoot->m_pEditorView->GetCanvas()->PointClient2Canvas( ptInClient, ptInCanvas ) ) {
			*pdwEffect = DROPEFFECT_NONE;
			return S_OK;
		}
		if ( m_pEditorRoot->m_pEditorPickEngine->IsPointInPickDestrict( ptInCanvas ) ) {
			*pdwEffect = DROPEFFECT_NONE;
			return S_OK;
		} else {
			//PosObjBase* pPosObjHit = NULL;

			//if ( m_pEditorRoot->m_pEditorLayoutEngine->CreatePosObj( ptInCanvas.x, ptInCanvas.y, &pPosObjHit ) ) {
			//	if ( pPosObjHit ) {
			//		unsigned int uCLIndex;
			//		unsigned int uXPosHitTest;
			//		unsigned int uStuffObjHeight;

			//		if ( pPosObjHit->GetPosition( uCLIndex, uXPosHitTest, uStuffObjHeight, m_pEditorRoot ) ) {
			//			m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( uCLIndex, uXPosHitTest );
			//		}
			//	}
			//}
			
		}
	}

	iendDropTarget = m_containerCFDropTargets.end();
	for ( itDropTarget = m_containerCFDropTargets.begin(); itDropTarget!=iendDropTarget; ++itDropTarget ) {
		hRes = (*itDropTarget)->DragOver( m_pEditorRoot, grfKeyState, pMouseInScreen, pdwEffect, &bEatEvent );
		if ( bEatEvent )
			return hRes;
	}
	
	*pdwEffect = DROPEFFECT_NONE;
	return S_OK;
}

HRESULT HMEditorDropTarget::DragLeave() {
	ATLTRACE( _T("Enter HMEditorDropTarget::DragLeave\n") );
	HRESULT hRes;
	cfdroptarget_container_type::iterator itDropTarget, iendDropTarget;
	BOOL bEatEvent = FALSE;

	iendDropTarget = m_containerCFDropTargets.end();
	for ( itDropTarget = m_containerCFDropTargets.begin(); itDropTarget!=iendDropTarget; ++itDropTarget ) {
		hRes = (*itDropTarget)->DragLeave( m_pEditorRoot, &bEatEvent );
		if ( bEatEvent )
			return hRes;
	}
	
	return S_OK;
}

BOOL HMEditorDropTarget::RegCFDropTarget2Front( CFDropTargetBase* pCFDropTargetObj ) {
	if ( _HasCFDropTarget( pCFDropTargetObj ) ) {
		assert( FALSE );
		return FALSE;
	}
	m_containerCFDropTargets.push_front( pCFDropTargetObj );
	return TRUE;
}

BOOL HMEditorDropTarget::RegCFDropTarget2Back( CFDropTargetBase* pCFDropTargetObj ) {
	if ( _HasCFDropTarget( pCFDropTargetObj ) ) {
		assert( FALSE );
		return FALSE;
	}	
	m_containerCFDropTargets.push_back( pCFDropTargetObj );
	return TRUE;
}

BOOL HMEditorDropTarget::_HasCFDropTarget( CFDropTargetBase* pCFDropTargetObj ) {
	cfdroptarget_container_type::iterator itCFDropTarget, iendCFDropTarget;

	iendCFDropTarget = m_containerCFDropTargets.end();
	for ( itCFDropTarget = m_containerCFDropTargets.begin(); itCFDropTarget!=iendCFDropTarget; ++itCFDropTarget ) {
		if ( *itCFDropTarget == pCFDropTargetObj )
			return TRUE;
	}
	return FALSE;
}

void HMEditorDropTarget::_DelAllCFDropTargets() {
	cfdroptarget_container_type::iterator itCFDropTarget, iendCFDropTarget;
	CFDropTargetBase* pCFDropTarget = NULL;

	iendCFDropTarget = m_containerCFDropTargets.end();
	for ( itCFDropTarget = m_containerCFDropTargets.begin(); itCFDropTarget!=iendCFDropTarget; ++itCFDropTarget ) {
		pCFDropTarget = *itCFDropTarget;
		if ( pCFDropTarget )
			delete pCFDropTarget;
	}
	m_containerCFDropTargets.clear();
}

