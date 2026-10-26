#include "stdafx.h"
#include "HMEditorWMPCursor.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorLayoutEngine.h"
#include "StuffObjBase.h"
#include "funcpack.h"
#include <assert.h>

HMEditorWMPCursor::HMEditorWMPCursor( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot )
, m_hCursorOld( NULL ) {
	HCURSOR hCursorNew;

	hCursorNew = ::LoadCursor( NULL, IDC_ARROW );
	m_hCursorOld = ::SetCursor( hCursorNew );
}

HMEditorWMPCursor::~HMEditorWMPCursor() {
	::SetCursor( m_hCursorOld );
}

void HMEditorWMPCursor::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORWNDMSGSINK_EVENT_MSG:
		{
			_On_HMEDITORWNDMSGSINK_EVENT_MSG( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void HMEditorWMPCursor::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	HMEditorWndMsg* pWndMsg = (HMEditorWndMsg*)pEventParam;
	if ( !pWndMsg ) return;
	
	switch ( pWndMsg->m_message )
	{
	case WM_SETCURSOR:
		{
			_On_WM_SETCURSOR( pWndMsg );
		}
		break;
	default:
		break;
	}
}

void HMEditorWMPCursor::_On_WM_SETCURSOR( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_SETCURSOR ) ) {
		assert( FALSE );
		return;
	}
	POINT ptInScreen;
	POINT ptInClient;
	POINT ptInCanvas;
	HWND hWndView;
	HMEditorCanvas* pEditorCanvas = NULL;
	RECT rcViewClient;
	const CanvasLineInfo* pCLInfoHit = NULL;
	unsigned int uCLIndexHit;
	StuffObjBase* pStuffObjHit = NULL;
	HCURSOR hCursorNew;
	HCURSOR hCursorDefault;

	if ( !::GetCursorPos( &ptInScreen ) ) {
		return;
	}
	hWndView = m_pEditorRoot->m_pEditorView->GetHWND();
	ptInClient = ptInScreen;
	::ScreenToClient( hWndView, &ptInClient );
	m_pEditorRoot->m_pEditorView->GetRect( rcViewClient );
	if ( !PtInRect( &rcViewClient, ptInClient ) )
		return;
	//
	pWndMsg->m_bEatWndMsg = TRUE;
	pWndMsg->m_lRes = 1;
	CFuncPack fpkSetDefaultCursor( ::SetCursor, ::LoadCursor( NULL, IDC_IBEAM ) );
	//
	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) ) {
		assert( FALSE );
		return;
	}
	//
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfoHit, &uCLIndexHit ) )
		return;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uCLIndexHit, ptInCanvas.x, &pStuffObjHit ) )
		return;
	if ( !pStuffObjHit ) {
		assert( FALSE );
		return;
	}
	hCursorNew = pStuffObjHit->_GetHCursor();

	if ( hCursorNew ) {
		fpkSetDefaultCursor.Cancel();
		::SetCursor( hCursorNew );
	}
	
}
