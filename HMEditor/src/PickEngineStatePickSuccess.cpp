#include "stdafx.h"
#include "PickEngineStatePickSuccess.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorFocusHive.h"
#include "HMEditorCaretEngine.h"
#include "StuffObjTxtSeg.h"
#include "PositionObj.h"
#include "HMEditorMisc.h"
#include "MemFuncPack.h"
#include <assert.h>

//
#define KEYDOWN_FLAG (0x8000)
//
CPickEngineStatePickSuccess::CPickEngineStatePickSuccess( HMEditorPickEngine* pEditorPickEngine )
: PickEngineStateBase( pEditorPickEngine ) {

}

CPickEngineStatePickSuccess::~CPickEngineStatePickSuccess() {

}

void CPickEngineStatePickSuccess::On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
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
		case WM_RBUTTONDOWN:
			{
				_On_WM_RBUTTONDOWN( pWndMsg );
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

void CPickEngineStatePickSuccess::ReSet() {
}

void CPickEngineStatePickSuccess::_On_WM_LBUTTONUP( HMEditorWndMsg* pWndMsg ) {
	ATLTRACE( _T("Enter CPickEngineStatePickSuccess::_On_WM_LBUTTONUP\n") );
	if ( !pWndMsg ) return;
	assert( pWndMsg->m_message == WM_LBUTTONUP );
	if ( pWndMsg->m_message != WM_LBUTTONUP )
		return;
	if ( !m_pEditorPickEngine->_IsMousePickEnable() )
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
	
	//
	pEditorRoot = m_pEditorPickEngine->m_pEditorRoot;
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	// check if mouse hit point in view.
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	ptInClient.x = GET_X_LPARAM(pWndMsg->m_lParam);
	ptInClient.y = GET_Y_LPARAM(pWndMsg->m_lParam);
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
		unsigned int uXPosPickEndOrigin = ptInCanvas.x;
		m_pEditorPickEngine->_SetPickEndPosObj( pPosObjHit, &uXPosPickEndOrigin );
	}
	//
	m_pEditorPickEngine->m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkExitNeutralGear( m_pEditorPickEngine->m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	m_pEditorPickEngine->_CheckPickEngineState();
	::OutputDebugString( _T("Enter CPickEngineStatePickSuccess::_On_WM_LBUTTONUP\n") );
}

void CPickEngineStatePickSuccess::_HitTestPickEnd( HMEditorRoot* pEditorRoot, POINT ptInClient ) {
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

void CPickEngineStatePickSuccess::_On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	ATLTRACE( _T("Enter CPickEngineStatePickSuccess::_On_WM_LBUTTONDOWN\n") );
	if ( !pWndMsg ) return;
	assert( pWndMsg->m_message == WM_LBUTTONDOWN );
	if ( pWndMsg->m_message != WM_LBUTTONDOWN )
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
	BOOL bShiftDown = FALSE;
	CaretObjBase* pCaretObjCur = NULL;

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
	if ( m_pEditorPickEngine->GetPickState() != HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS ) {
		assert( FALSE );
		return; // state unexpected.
	}
	//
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

	//
	m_pEditorPickEngine->m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkExitNeutralGear( m_pEditorPickEngine->m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );

	// check ptInCanvas if in the range of PickBeginPosObj to PickEndPosObj
	if ( m_pEditorPickEngine->_IsPointInPickDestrict( ptInCanvas ) ) {
		// enter move pick district mode.
		m_pEditorPickEngine->_SetLBtnDownMoveBeginPoint( ptInCanvas );
		//
		m_pEditorPickEngine->_CheckPickEngineState();
		//
		assert( HMEditorPickEngine::EPICKSTATE_MOVE_STUFFOBJ == m_pEditorPickEngine->GetPickState() );
		return;
	} else {
		// out of pick district. so we need re-confirm pick stuff object.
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
	
	::OutputDebugString( _T("Enter CPickEngineStatePickSuccess::_On_WM_LBUTTONDOWN\n") );
}

void CPickEngineStatePickSuccess::_On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	ATLTRACE( _T("Enter CPickEngineStatePickSuccess::_On_WM_RBUTTONDOWN\n") );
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

void CPickEngineStatePickSuccess::_On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg ) {
	ATLTRACE( _T("Enter CPickEngineStatePickSuccess::_On_WM_KEYDOWN\n") );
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

void CPickEngineStatePickSuccess::_On_VK_A( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_CONTROL );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->PickAll();
	}
}

void CPickEngineStatePickSuccess::_On_VK_LEFT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Left();
	}
}

void CPickEngineStatePickSuccess::_On_VK_RIGHT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Right();
	}
}

void CPickEngineStatePickSuccess::_On_VK_UP( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Up();
	}
}

void CPickEngineStatePickSuccess::_On_VK_DOWN( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Down();
	}
}

void CPickEngineStatePickSuccess::_On_VK_HOME( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_Home();
	}
}

void CPickEngineStatePickSuccess::_On_VK_END( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	SHORT sKeyState = ::GetAsyncKeyState( VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		m_pEditorPickEngine->_MovePickEndPos_End();
	}
}

void CPickEngineStatePickSuccess::_On_WM_KILLFOCUS( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg ) return;
	assert( pWndMsg->m_message == WM_KILLFOCUS );
	if ( pWndMsg->m_message != WM_KILLFOCUS )
		return;
	assert( m_pEditorPickEngine );
	
	// disable mouse pick.
	m_pEditorPickEngine->_EnableMousePick( FALSE );
}

void CPickEngineStatePickSuccess::_On_WM_MOUSEMOVE( HMEditorWndMsg* pWndMsg ) {
	ATLTRACE( _T("Enter CPickEngineStatePickSuccess::_On_WM_MOUSEMOVE\n") );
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
	//{
	//	TCHAR szMsg[100];
	//	_stprintf_s( szMsg, _T("ptInClient.x:%d, ptInClient.y:%d\n"), ptInClient.x, ptInClient.y );
	//	::OutputDebugString( szMsg );
	//}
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
	
	//{	
	//	TCHAR szMsg[200];
	//	
	//	static unsigned int s_indexData = 0;
	//	++s_indexData;
	//	_stprintf_s( szMsg, _T("Enter %u CPickEngineStatePickSuccess::_On_WM_MOUSEMOVE\n"), s_indexData );
	//	::OutputDebugString( szMsg );
	//}
}