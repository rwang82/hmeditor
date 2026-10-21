#include "stdafx.h"
#include "PickEngineStateInit.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorFocusHive.h"
#include "StuffObjTxtSeg.h"
#include "PositionObj.h"
#include "HMEditorMisc.h"
#include <assert.h>
//
#define KEYDOWN_FLAG (0x8000)
//
CPickEngineStateInit::CPickEngineStateInit( HMEditorPickEngine* pEditorPickEngine ) 
: PickEngineStateBase( pEditorPickEngine ) {}

CPickEngineStateInit::~CPickEngineStateInit() {}

void CPickEngineStateInit::On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG )
		return;
	HMEditorWndMsg* pWndMsg = (HMEditorWndMsg*)pEventParam;
	if ( !pWndMsg ) return;

	switch ( pWndMsg->m_message ) {
		case WM_LBUTTONDOWN:
			{
				_On_WM_LBUTTONDOWN( pWndMsg );
			}
			break;
		case WM_LBUTTONUP:
			{
				_On_WM_LBUTTONUP( pWndMsg );
			}
			break;
		case WM_MOUSEMOVE:
			{
				_On_WM_MOUSEMOVE( pWndMsg );
			}
			break;
		case WM_KILLFOCUS:
			{
				_On_WM_KILLFOCUS( pWndMsg );
			}
			break;
		case WM_KEYDOWN:
			{
				_On_WM_KEYDOWN( pWndMsg );
			}
			break;
		default:
			break;
	}
}

void CPickEngineStateInit::ReSet() {
	
}

void CPickEngineStateInit::_On_VK_A( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_CONTROL );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->PickAll();
	}
}

void CPickEngineStateInit::_On_VK_LEFT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Left();
	}
}

void CPickEngineStateInit::_On_VK_RIGHT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Right();
	}
}

void CPickEngineStateInit::_On_VK_UP( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Up();
	}
}

void CPickEngineStateInit::_On_VK_DOWN( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Down();
	}
}

void CPickEngineStateInit::_On_VK_HOME( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Home();
	}
}

void CPickEngineStateInit::_On_VK_END( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_End();
	}
}

void CPickEngineStateInit::_On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg ) return;
	if ( pWndMsg->m_message != WM_KEYDOWN ) {
		assert( FALSE );
		return;
	}
	if ( !FOCUSHIVE_INSTANCE->IsIAmHere( EFOCUSTYPE_KEYBOARD, m_pEditorPickEngine->m_pEditorRoot ) ) 
		return;
	HWND hWnd = pWndMsg->m_hWnd;
	UINT message = pWndMsg->m_message;
	WPARAM wParam = pWndMsg->m_wParam;
	LPARAM lParam = pWndMsg->m_lParam;
	
	//
	switch ( wParam )
	{
	case 'A':
		{
			_On_VK_A( hWnd, message, wParam, lParam );
		}
		break;
	case VK_LEFT:
		{
			_On_VK_LEFT( hWnd, message, wParam, lParam );
		}
		break;
	case VK_RIGHT:
		{
			_On_VK_RIGHT( hWnd, message, wParam, lParam );
		}
		break;
	case VK_UP:
		{
			_On_VK_UP( hWnd, message, wParam, lParam );
		}
		break;
	case VK_DOWN:
		{
			_On_VK_DOWN( hWnd, message, wParam, lParam );
		}
		break;
	case VK_HOME:
		{
			_On_VK_HOME( hWnd, message, wParam, lParam );
		}
		break;
	case VK_END:
		{
			_On_VK_END( hWnd, message, wParam, lParam );
		}
		break;
	default:
		break;
	}
}

void CPickEngineStateInit::_On_WM_KILLFOCUS( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg ) return;
	assert( pWndMsg->m_message == WM_KILLFOCUS );
	if ( pWndMsg->m_message != WM_KILLFOCUS )
		return;
	assert( m_pEditorPickEngine );
	// cancel pick start position.
	m_pEditorPickEngine->_SetPickStartPosObj( NULL );
	// disable mouse pick.
	m_pEditorPickEngine->_EnableMousePick( FALSE );
}

void CPickEngineStateInit::_HitTestPickEnd( HMEditorRoot* pEditorRoot, POINT ptInClient ) {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return;
	}
	HMEditorCanvas* pEditorCanvas = NULL;
	POINT ptInCanvas;
	unsigned int uCanvasLineIndex;
	unsigned int uCanvasLineCount;
	unsigned int uStuffObjCount;
	const CanvasLineInfo* pCLInfo = NULL;
	PosObjBase* pPosObjHit = NULL;
	unsigned int uXPosPickEndOrigin;

	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return;
	if ( ptInCanvas.x < 0 ) 
		ptInCanvas.x = 0;
	if ( ptInCanvas.y < 0 ) 
		ptInCanvas.y = 0;
	//
	uCanvasLineCount = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	assert( uCanvasLineCount != 0 );
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfo, &uCanvasLineIndex ) ) {
		if ( uCanvasLineCount == 0 )
			return;
		pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetEndLineInfo();
		uCanvasLineIndex = uCanvasLineCount - 1;
	}
	assert( pCLInfo );
	if ( !pCLInfo ) 
		return;
	uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();

	//
	if ( !m_pEditorPickEngine->_CreatePosObj( uCanvasLineIndex, ptInCanvas.x, &pPosObjHit ) ) {
		assert( FALSE );
		return;
	}
	assert( pPosObjHit );
	if ( !pPosObjHit ) 
		return;

	uXPosPickEndOrigin = ptInCanvas.x;
	m_pEditorPickEngine->_SetPickEndPosObj( pPosObjHit, &uXPosPickEndOrigin );

	// trigger m_pEditorPickEngine to check new State.
	m_pEditorPickEngine->_CheckPickEngineState();
}

void CPickEngineStateInit::_On_WM_MOUSEMOVE( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg ) return;
	assert( pWndMsg->m_message == WM_MOUSEMOVE );
	if ( pWndMsg->m_message != WM_MOUSEMOVE )
		return;
	// if left mouse button have not been pressed. skip.
	if ( !( pWndMsg->m_wParam &= MK_LBUTTON ) )
		return;
	if ( !m_pEditorPickEngine->_IsMousePickEnable() )
		return;
	HMEditorRoot* pEditorRoot = NULL;
	POINT ptInClient;

	pEditorRoot = m_pEditorPickEngine->m_pEditorRoot;
	ptInClient.x = GET_X_LPARAM(pWndMsg->m_lParam);
	ptInClient.y = GET_Y_LPARAM(pWndMsg->m_lParam);

	_HitTestPickEnd( pEditorRoot, ptInClient );
}

void CPickEngineStateInit::_On_WM_LBUTTONUP( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg ) return;
	assert( pWndMsg->m_message == WM_LBUTTONUP );
	if ( pWndMsg->m_message != WM_LBUTTONUP )
		return;
	if ( !m_pEditorPickEngine->m_pPosObjPickStart ) {
		return;
	}
	if ( !m_pEditorPickEngine-> _IsMousePickEnable() )
		return;
	HMEditorRoot* pEditorRoot = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	RECT rcViewInWnd;
	POINT ptInClient;
	POINT ptInCanvas;
	unsigned int uCanvasLineIndex;
	unsigned int uCanvasLineCount;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uStuffObjCount;
	StuffObjBase* pStuffObjHit = NULL;
	PosObjBase* pPosObjHit = NULL;
	unsigned int uXPosPickEndOrigin;

	pEditorRoot = m_pEditorPickEngine->m_pEditorRoot;
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	// check if mouse hit point in view.
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	ptInClient.x = GET_X_LPARAM(pWndMsg->m_lParam);
	ptInClient.y = GET_Y_LPARAM(pWndMsg->m_lParam);
	//
	// disable mouse pick.
	m_pEditorPickEngine->_EnableMousePick( FALSE );
	//if ( !::PtInRect( &rcViewInWnd, ptInClient ) )
	//	return;
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return;
	if ( ptInCanvas.x < 0 ) 
		ptInCanvas.x = 0;
	if ( ptInCanvas.y < 0 ) 
		ptInCanvas.y = 0;
	//
	uCanvasLineCount = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	assert( uCanvasLineCount != 0 );
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfo, &uCanvasLineIndex ) ) {
		if ( uCanvasLineCount == 0 )
			return;
		pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetEndLineInfo();
		uCanvasLineIndex = uCanvasLineCount - 1;
	}
	assert( pCLInfo );
	if ( !pCLInfo ) 
		return;
	uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
	//
	if ( !m_pEditorPickEngine->_CreatePosObj( uCanvasLineIndex, ptInCanvas.x, &pPosObjHit ) ) {
		assert( FALSE );
		return;
	}
	assert( pPosObjHit );
	if ( !pPosObjHit ) 
		return;
	//
	if ( m_pEditorPickEngine->m_pPosObjPickStart->IsEqual( pPosObjHit, m_pEditorPickEngine->m_pEditorRoot ) ) {
		m_pEditorPickEngine->_SetPickStartPosObj( NULL );
		delete pPosObjHit;
		pPosObjHit = NULL;
	} else {
		uXPosPickEndOrigin = ptInCanvas.x;
		m_pEditorPickEngine->_SetPickEndPosObj( pPosObjHit, &uXPosPickEndOrigin );
	}
	
	m_pEditorPickEngine->_CheckPickEngineState();
	::OutputDebugString( _T("Enter CPickEngineStateInit::_On_WM_LBUTTONUP\n") );
}

void CPickEngineStateInit::_On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg ) return;
	assert( pWndMsg->m_message == WM_LBUTTONDOWN );
	if ( pWndMsg->m_message != WM_LBUTTONDOWN )
		return;
	HMEditorRoot* pEditorRoot = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	RECT rcViewInWnd;
	POINT ptInClient;
	POINT ptInCanvas;
	unsigned int uCanvasLineCount; 
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCanvasLineIndex;
	StuffObjBase* pStuffObjHit = NULL;
	unsigned int uStuffObjIndex;
	unsigned int uStuffObjCount;
	PosObjBase* pPosObjNew = NULL;
	unsigned int uXPosPickEndOrigin;
	BOOL bShiftDown = FALSE;
	CaretObjBase* pCaretObjCur = NULL;

	pEditorRoot = m_pEditorPickEngine->m_pEditorRoot;
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	// check if mouse hit point in view.
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	ptInClient.x = LOWORD(pWndMsg->m_lParam);
	ptInClient.y = HIWORD(pWndMsg->m_lParam);
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) ) {
		//m_pEditorPickEngine->_SetPickStartPosObj( NULL );
		//m_pEditorPickEngine->_SetPickEndPosObj( NULL );
		//m_pEditorPickEngine->_CheckPickEngineState();
		return;
	}
	
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		bShiftDown = TRUE;
	}
	if ( bShiftDown ) {
		if ( !m_pEditorPickEngine->m_pPosObjPickStart ) {
			pCaretObjCur = pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
			if ( pCaretObjCur ) {
				PosObjBase* pPosObjPickStart = NULL;
				pPosObjPickStart = pCaretObjCur->CreatePosObj();
				m_pEditorPickEngine->_SetPickStartPosObj( pPosObjPickStart );
			}
		}
		if ( m_pEditorPickEngine->m_pPosObjPickStart ) {
			_HitTestPickEnd( pEditorRoot, ptInClient );
			return;
		}
	}

	// clear pick position object.
	m_pEditorPickEngine->_SetPickStartPosObj( NULL );
	m_pEditorPickEngine->_SetPickEndPosObj( NULL );
	// get ptInCanvas
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return;
	uCanvasLineCount = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	assert( uCanvasLineCount != 0 );
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfo, &uCanvasLineIndex ) ) {
		if ( uCanvasLineCount == 0 )
			return;
		pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetEndLineInfo();
		uCanvasLineIndex = uCanvasLineCount - 1;
	}
	assert( pCLInfo );
	if ( !pCLInfo ) 
		return;
	uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();

	// check if any stuff object have been picked.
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
			m_pEditorPickEngine->_SetLBtnDownMoveBeginPoint( ptInCanvas );
			
			// trigger m_pEditorPickEngine to check new State.
			m_pEditorPickEngine->_CheckPickEngineState();
			//
			return;
		}
	} 

	// find the pick start position object.
	if ( !m_pEditorPickEngine->_CreatePosObj( uCanvasLineIndex, ptInCanvas.x, &pPosObjNew ) ) {
		assert( FALSE );
		return;
	}
	if ( !pPosObjNew ) {
		assert( FALSE );
		return;
	}
	m_pEditorPickEngine->_SetPickStartPosObj( pPosObjNew );

	//
	assert( m_pEditorPickEngine->m_pPosObjPickStart );
	if ( !m_pEditorPickEngine->m_pPosObjPickStart )
		return;
	
	// trigger m_pEditorPickEngine to check new State.
	m_pEditorPickEngine->_CheckPickEngineState();

	// enable mouse pick.
	m_pEditorPickEngine->_EnableMousePick( TRUE );
}