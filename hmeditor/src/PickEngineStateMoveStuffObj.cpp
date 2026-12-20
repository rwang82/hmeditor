#include "stdafx.h"
#include "PickEngineStateMoveStuffObj.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorController.h"
#include "HMEditorCanvas.h"
#include "HMEditorView.h"
#include "HMEditorMisc.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorDragData.h"
#include "HMEditorDropSource.h"
#include "CmdDeletePickedObjs.h"
#include "CmdDeleteStuffObjById.h"
#include "DataImportJson.h"
#include "CaretObjBase.h"
#include "StuffObjBase.h"
#include "PositionObj.h"
#include "funcpack.h"
#include "MemFuncPack.h"
#include "tchar.h"
#include <assert.h>

// the drag data is the JSON export: an object that cannot travel through it
// (no Accept override, or no import factory for its type) would be deleted
// at the start of the drag and nothing would be re-inserted at the drop, so
// a range that holds one is not movable at all (R30 DragGuard)
static BOOL _HasUnexportableStuffObj( HMEditorRoot* pEditorRoot, const std::deque< unsigned int >& containerStuffObjIds ) {
	std::deque< unsigned int >::const_iterator itId, iendId;
	StuffObjBase* pStuffObj = NULL;

	iendId = containerStuffObjIds.end();
	for ( itId = containerStuffObjIds.begin(); itId != iendId; ++itId ) {
		if ( !pEditorRoot->m_pEditorData->GetStuffObjById( *itId, &pStuffObj ) )
			continue;
		if ( !pStuffObj->IsJsonExportable() )
			return TRUE;
	}
	return FALSE;
}

CPickEngineStateMoveStuffObj::CPickEngineStateMoveStuffObj( HMEditorPickEngine* pEditorPickEngine )
: PickEngineStateBase( pEditorPickEngine ) {}

CPickEngineStateMoveStuffObj::~CPickEngineStateMoveStuffObj() {}

void CPickEngineStateMoveStuffObj::On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG )
		return;
	HMEditorWndMsg* pWndMsg = (HMEditorWndMsg*)pEventParam;
	if ( !pWndMsg ) return;

	switch ( pWndMsg->m_message ) {
		case WM_LBUTTONDOWN:
			_On_WM_LBUTTONDOWN( pWndMsg );
			break;
		case WM_LBUTTONUP:
			_On_WM_LBUTTONUP( pWndMsg );
			break;
		case WM_MOUSEMOVE:
			_On_WM_MOUSEMOVE( pWndMsg );
			break;
		case WM_KILLFOCUS:
			_On_WM_KILLFOCUS( pWndMsg );
			break;
		case WM_RBUTTONDOWN:
			_On_WM_RBUTTONDOWN( pWndMsg );
			break;
		default:
			break;
	}
}

void CPickEngineStateMoveStuffObj::ReSet() {

}


void CPickEngineStateMoveStuffObj::_On_WM_KILLFOCUS( HMEditorWndMsg* pWndMsg ) {
	assert( pWndMsg->m_message == WM_KILLFOCUS );
	if ( pWndMsg->m_message != WM_KILLFOCUS )
		return;
	m_pEditorPickEngine->_ClearLBtnDownMoveBeginPoint();
	m_pEditorPickEngine->_CheckPickEngineState();
}

void CPickEngineStateMoveStuffObj::_On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	assert( FALSE );
}

void CPickEngineStateMoveStuffObj::_On_WM_LBUTTONUP( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg ) return;
	assert( pWndMsg->m_message == WM_LBUTTONUP );
	if ( pWndMsg->m_message != WM_LBUTTONUP )
		return;
	if ( m_pEditorPickEngine->GetPickState() != HMEditorPickEngine::EPICKSTATE_MOVE_STUFFOBJ ) {
		assert( FALSE );
		return;
	}
	HMEditorRoot* pEditorRoot = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	RECT rcViewInWnd;
	POINT ptInClient;
	POINT ptInCanvas;
	CaretObjBase* pNewCaretObj = NULL;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCanvasLineIndex;
	StuffObjBase* pStuffObjHit = NULL;
	unsigned int uStuffObjIndex;
	unsigned int uXPosPickEndOrigin;

	pEditorRoot = m_pEditorPickEngine->m_pEditorRoot;
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	// check if mouse hit point in view.
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	ptInClient.x = GET_X_LPARAM(pWndMsg->m_lParam);
	ptInClient.y = GET_Y_LPARAM(pWndMsg->m_lParam);
	//
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) ) {
		if ( m_pEditorPickEngine->m_ptLBtnDownMoveBegin ) {
			m_pEditorPickEngine->_ClearLBtnDownMoveBeginPoint();
			m_pEditorPickEngine->_CheckPickEngineState();
		}
		//
		return;
	}
	m_pEditorPickEngine->_ClearLBtnDownMoveBeginPoint();
	// get ptInCanvas
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return;
	//
	m_pEditorPickEngine->m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkExitNeutralGear( m_pEditorPickEngine->m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	if ( m_pEditorPickEngine->_IsPointInPickDestrict( ptInCanvas ) ) {
		pEditorCanvas->AddStopUpdate2ViewRefCount();
		CMemFuncPack mfpkUpdate2View( pEditorCanvas, &HMEditorCanvas::UpdateCanvas2View );
		CMemFuncPack mfpkReleaseStopUpdate2ViewRefCount( pEditorCanvas, &HMEditorCanvas::ReleaseStopUpdate2ViewRefCount );
		
		m_pEditorPickEngine->_SetPickStartPosObj( NULL );
		m_pEditorPickEngine->_SetPickEndPosObj( NULL );
		// trigger m_pEditorPickEngine to check new State.
		m_pEditorPickEngine->_CheckPickEngineState(); 

		mfpkExitNeutralGear.Do();
		// set new caret 
		if ( HMEditorCaretEngine::CreateCaretObj( m_pEditorPickEngine->m_pEditorRoot, ptInCanvas, &pNewCaretObj ) ) {
			if ( !pNewCaretObj ) {
				assert( FALSE );
				return;
			}
			m_pEditorPickEngine->m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );
		}
		
		// 
		if ( pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfo, &uCanvasLineIndex ) ) {
			if ( pEditorRoot->m_pEditorLayoutEngine->HitTest( uCanvasLineIndex, ptInCanvas.x, &pStuffObjHit ) ) {
				if ( pStuffObjHit->IsSupportClickPick() ) {
					// get uStuffObjIndex
					if ( !pEditorRoot->m_pEditorData->GetStuffObjIndex( pStuffObjHit->GetId(), uStuffObjIndex ) ) {
						assert( FALSE );
						return;
					}
					PosObjBase* pPickStartPosObj = NULL;
					PosObjBase* pPickEndPosObj = NULL;
					unsigned int uSSLCount;
					StuffSegmentLocationInfo* pSSLInfo = NULL;

					uSSLCount = pStuffObjHit->GetSSLInfoCount();
					if ( uSSLCount == 0 ) {
						assert( FALSE );
						return;
					}
					pSSLInfo = pStuffObjHit->GetSSLInfo( 0 );
					pPickStartPosObj = pStuffObjHit->CreatePosObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart, pEditorRoot );
					if ( !pPickStartPosObj )
						pPickStartPosObj = new CPosObjStone( uStuffObjIndex, CPosObjStone::ESIDETYPE_LEFT );
					pSSLInfo = pStuffObjHit->GetSSLInfo( uSSLCount - 1 );
					pPickEndPosObj = pStuffObjHit->CreatePosObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, pEditorRoot );
					if ( !pPickEndPosObj )
						pPickEndPosObj = new CPosObjStone( uStuffObjIndex, CPosObjStone::ESIDETYPE_RIGHT );

					m_pEditorPickEngine->_SetPickStartPosObj( pPickStartPosObj );
					uXPosPickEndOrigin = ptInCanvas.x;
					m_pEditorPickEngine->_SetPickEndPosObj( pPickEndPosObj, &uXPosPickEndOrigin );

					// trigger m_pEditorPickEngine to check new State.
					m_pEditorPickEngine->_CheckPickEngineState();
					//
					return;
				}
			}
		}
		
		// do nothing.
	} else {
		//m_pEditorPickEngine->_SetPickStartPosObj( NULL );
		//m_pEditorPickEngine->_SetPickEndPosObj( NULL );
		// do some cut & copy operation.


		mfpkExitNeutralGear.Do();

		// trigger m_pEditorPickEngine to check new State.
		m_pEditorPickEngine->_CheckPickEngineState();

	}
	

}

void CPickEngineStateMoveStuffObj::_On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg ) return;
	assert( pWndMsg->m_message == WM_RBUTTONDOWN );
	if ( pWndMsg->m_message != WM_RBUTTONDOWN )
		return;
	HMEditorRoot* pEditorRoot = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	RECT rcViewInWnd;
	POINT ptInClient;
	POINT ptInCanvas;
	unsigned int uCanvasLineIndex;
	unsigned int uCanvasLineCount;
	const CanvasLineInfo* pCLInfo = NULL;
	PosObjBase* pPosObjHit = NULL;

	pEditorRoot = m_pEditorPickEngine->m_pEditorRoot;
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	// check if mouse hit point in view.
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	ptInClient.x = LOWORD(pWndMsg->m_lParam);
	ptInClient.y = HIWORD(pWndMsg->m_lParam);
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) ) {
		return;
	}
	// get ptInCanvas
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return;
	if ( !m_pEditorPickEngine->_IsPointInPickDestrict( ptInCanvas ) ) {
		m_pEditorPickEngine->_SetPickStartPosObj( NULL );
		m_pEditorPickEngine->_SetPickEndPosObj( NULL );
		// 
		uCanvasLineCount = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
		if ( uCanvasLineCount == 0 ) {
			assert( FALSE );
			return; 
		}
		if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfo, &uCanvasLineIndex ) ) {
			assert( m_pEditorPickEngine->m_pPosObjPickEnd == NULL );
			//
			pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetEndLineInfo();
			uCanvasLineIndex = uCanvasLineCount - 1;
		}
		assert( pCLInfo );
		if ( !pCLInfo ) 
			return;
		//
		if ( !m_pEditorPickEngine->_CreatePosObj( uCanvasLineIndex, ptInCanvas.x, &pPosObjHit ) ) {
			assert( FALSE );
			return;
		}
		//
		m_pEditorPickEngine->_SetPickStartPosObj( pPosObjHit );
	}

	//
	assert( m_pEditorPickEngine->m_pPosObjPickStart );
	if ( !m_pEditorPickEngine->m_pPosObjPickStart )
		return;

	// trigger m_pEditorPickEngine to check new State.
	m_pEditorPickEngine->_CheckPickEngineState();

	// enable mouse pick.
	m_pEditorPickEngine->_EnableMousePick( TRUE );
}

void CPickEngineStateMoveStuffObj::_On_WM_MOUSEMOVE( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg ) return;
	if ( pWndMsg->m_message != WM_MOUSEMOVE ) {
		assert( FALSE );
		return;
	}
	if ( !(pWndMsg->m_wParam & MK_LBUTTON) ) {
		return;
	}
	if ( m_pEditorPickEngine->GetPickState() != HMEditorPickEngine::EPICKSTATE_MOVE_STUFFOBJ ) {
		assert( FALSE );
		return;
	}
	const PosObjBase* pPosPickForward = NULL;
	const PosObjBase* pPosPickBackward = NULL;
	HMEditorRoot* pEditorRoot = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	std::string strDataExportJson;
	HMEditorDragData dragData;
	HMEditorDropSource dropSource;
	DWORD dwOKEffects;
	DWORD dwEffect;
	HRESULT hr;
	unsigned int uCFFmtDataExportJson;
	CaretObjBase* pCaretObjCur = NULL;
	PosObjBase* pPosObjCur = NULL;
	std::deque< unsigned int > containerPickedStuffObjIdsBeforeDrag;
	std::deque< unsigned int > containerPickedStuffObjIdsAfterDrag;
	unsigned int uStuffObjIdCount;

	pEditorRoot = m_pEditorPickEngine->m_pEditorRoot;
	if ( !m_pEditorPickEngine->GetPickRange( &pPosPickForward, &pPosPickBackward ) ) {
		assert( FALSE );
		return;
	}
	if ( pPosPickForward->IsEqual( pPosPickBackward, pEditorRoot ) ) {
		return;
	}

	// not movable: an object in the range would be lost by the move (see
	// _HasUnexportableStuffObj) - leave the selection in place, delete nothing
	if ( !GetPickedStuffObjIds( pEditorRoot, containerPickedStuffObjIdsBeforeDrag ) ) {
		assert( FALSE );
		return;
	}
	if ( _HasUnexportableStuffObj( pEditorRoot, containerPickedStuffObjIdsBeforeDrag ) )
		return;

	if ( !ExportDataJson( pEditorRoot, pPosPickForward, pPosPickBackward, strDataExportJson ) ) {
		assert( FALSE );
		return;
	}
	
	//
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	pEditorCanvas->AddStopUpdate2ViewRefCount();
	CMemFuncPack mfpkUpdateCanvas2View( pEditorCanvas, &HMEditorCanvas::UpdateCanvas2View );
	CMemFuncPack mfpkReleaseStopUpdate2ViewRefCount( pEditorCanvas, &HMEditorCanvas::ReleaseStopUpdate2ViewRefCount );
	
	//
	pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( pEditorRoot );
	pCaretObjCur = pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
	if ( !pCaretObjCur ) {
		assert( FALSE );
		return;
	}
	pPosObjCur = pCaretObjCur->CreatePosObj();
	if ( !pPosObjCur ) {
		assert( FALSE );
		return;
	}
	CFuncPack fpkDestroyPosObj( gfnDelAnyObj< PosObjBase >, pPosObjCur );
	
	//
	CDataImportJson dataImportJson( strDataExportJson, pEditorRoot, TRUE );
	if ( !dataImportJson.CanImport2Editor() ) {
		assert( FALSE );
		return;
	}
	if ( !dataImportJson.DoImport2Editor( pPosObjCur ) ) {
		assert( FALSE );
		return;
	}
	
	//
	if ( !GetPickedStuffObjIds( pEditorRoot, containerPickedStuffObjIdsBeforeDrag ) ) {
		assert( FALSE );
		return;
	}
	
	//
	m_pEditorPickEngine->_EnterDragDropMode();
	CMemFuncPack mfpkExitDragDropMode( m_pEditorPickEngine, &HMEditorPickEngine::_ExitDragDropMode );	
	//
	uCFFmtDataExportJson = ::RegisterClipboardFormat( CF_NAME_HMEDITOR_DATAEXPORT_JSON );
	FORMATETC fmtetc = {0};
	fmtetc.cfFormat = uCFFmtDataExportJson;
	fmtetc.dwAspect = DVASPECT_CONTENT;
	fmtetc.lindex = -1;
	fmtetc.tymed = TYMED_HGLOBAL;
	STGMEDIUM medium = {0};
	medium.tymed = TYMED_HGLOBAL;
	const char* strData = strDataExportJson.c_str();
	medium.hGlobal = GlobalAlloc(GMEM_MOVEABLE, strlen( strData )+1 ); //for NULL
	char* pMem = (char*)GlobalLock(medium.hGlobal);
	strcpy( pMem, strData );
	GlobalUnlock(medium.hGlobal);
	//
	dragData.SetData( &fmtetc, &medium, FALSE );
	//
	dwOKEffects = DROPEFFECT_MOVE|DROPEFFECT_COPY;
	hr = ::DoDragDrop( &dragData, &dropSource, dwOKEffects, &dwEffect );
	switch ( hr )
	{
	case E_OUTOFMEMORY: 
		{
		}
		break;
	case DRAGDROP_S_DROP:
		{
			if ( dwEffect & DROPEFFECT_COPY ) {
				// need do nothing.
			} else if ( dwEffect & DROPEFFECT_MOVE ) {


				if ( !GetPickedStuffObjIds( pEditorRoot, containerPickedStuffObjIdsAfterDrag ) ) {
					assert( FALSE );
					return;
				}
				
				// delete stuffobjs picked.
				pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeleteStuffObjById >( pEditorRoot, containerPickedStuffObjIdsBeforeDrag );

				//
				uStuffObjIdCount = containerPickedStuffObjIdsAfterDrag.size();
				if ( uStuffObjIdCount > 0 ) {
					if ( SameStuffObjIds( containerPickedStuffObjIdsBeforeDrag, containerPickedStuffObjIdsAfterDrag ) ) {
						// means drop to outside, do nothing.
					} else {
						// means drop to inside of HMEditor.
						::SetPickState( pEditorRoot, containerPickedStuffObjIdsAfterDrag[ 0 ], containerPickedStuffObjIdsAfterDrag[ uStuffObjIdCount - 1 ] );
					}
				}
			}
		}
		break;
	case DRAGDROP_S_CANCEL:
		{
		}
		break;
	default:
		{
		}
		break;
	}

	m_pEditorPickEngine->_ClearLBtnDownMoveBeginPoint();
	m_pEditorPickEngine->_CheckPickEngineState();

}

BOOL CPickEngineStateMoveStuffObj::SameStuffObjIds( const std::deque< unsigned int >& containerStuffObjIdsLHV, const std::deque< unsigned int >& containerStuffObjIdsRHV ) {
	if ( containerStuffObjIdsLHV.size() != containerStuffObjIdsRHV.size() )
		return FALSE;
	unsigned int uStuffObjIdCount;

	uStuffObjIdCount = containerStuffObjIdsLHV.size();
	for ( unsigned int uIndex = 0; uIndex<uStuffObjIdCount; ++uIndex ) {
		if ( containerStuffObjIdsLHV[ uIndex ] != containerStuffObjIdsRHV[ uIndex ] )
			return FALSE;
	}
	
	return TRUE;
}

