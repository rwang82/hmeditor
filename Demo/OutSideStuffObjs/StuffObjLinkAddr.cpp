#include "stdafx.h"
#include "StuffObjLinkAddr.h"
#include "../../hmeditor/inc/HMEditorCanvas.h"
#include "../../hmeditor/inc/FontDepository.h"
#include "../../hmeditor/inc/HMEditorWndMsgSink.h"
#include "../../hmeditor/inc/HMEditorRoot.h"
#include "../../hmeditor/inc/HMEditorLayoutEngine.h"
#include "../../hmeditor/inc/HMEditorView.h"
#include "../../hmeditor/inc/HMEditorCanvas.h"
#include "../../hmeditor/Common/MemFuncPack.h"
#include "shellapi.h"
#include <assert.h>
//
#ifndef GET_X_LPARAM
#	define GET_X_LPARAM( lParam ) (INT16)LOWORD( lParam )
#endif //GET_X_LPARAM
//
#ifndef GET_Y_LPARAM
#	define GET_Y_LPARAM( lParam ) (INT16)HIWORD( lParam )
#endif //GET_Y_LPARAM
//
#define SOLA_FLAG_NONE (0x00000000)
#define SOLA_FLAG_LBTNDOWN (0x00000001)
#define SOLA_FLAG_MOUSEMOVE_IN (0x00000002)
//
static COLORREF GetLinkAddrTxtColor();
//
CStuffObjLinkAddr::CStuffObjLinkAddr( const string_type& strLinkAddr, unsigned int uFontId, HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale ) 
: CStuffObjTxtSeg( strLinkAddr, uFontId, GetLinkAddrTxtColor(), pEditorCanvas, uZoomScale )
, m_uFlag( SOLA_FLAG_NONE )
{}
//
CStuffObjLinkAddr::~CStuffObjLinkAddr() {}
//
void CStuffObjLinkAddr::Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View ) {
	CStuffObjTxtSeg::Show( pEditorRoot, pEditorCanvas, bUpdate2View );
}
//
CaretObjBase* CStuffObjLinkAddr::_CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {
	
	return NULL;
}
//
PosObjBase* CStuffObjLinkAddr::_CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {

	return NULL;
}
//
HCURSOR CStuffObjLinkAddr::_GetHCursor() {
	return ::LoadCursor( NULL, IDC_HAND );
}
//
void CStuffObjLinkAddr::_OnWndMsg( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot ) {
	if ( !pWndMsg || !pEditorRoot ) {
		assert( FALSE );
		return;
	}
	switch ( pWndMsg->m_message )
	{
	case WM_LBUTTONDOWN:
		{
			_On_WM_LBUTTONDOWN( pWndMsg, pEditorRoot );
		}
		break;
	case WM_LBUTTONDBLCLK:
		{
			_On_WM_LBUTTONDBLCLK( pWndMsg, pEditorRoot );
		}
		break;
	case WM_LBUTTONUP:
		{
			_On_WM_LBUTTONUP( pWndMsg, pEditorRoot );
		}
		break;
	case WM_MOUSEMOVE:
		{
			_On_WM_MOUSEMOVE( pWndMsg, pEditorRoot );
		}
		break;
	default:
		break;
	}
}

void CStuffObjLinkAddr::_On_WM_LBUTTONDBLCLK( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot ) {
	_On_WM_LBUTTONDOWN( pWndMsg, pEditorRoot );
}

void CStuffObjLinkAddr::_On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot ) {
	if ( !pWndMsg || !pEditorRoot || ( pWndMsg->m_message != WM_LBUTTONDOWN ) ) {
		assert( FALSE );
		return;
	}
	POINT ptInClient;
	POINT ptInCanvas;
	RECT rcViewInWnd;
	const CanvasLineInfo* pCLInfoHit = NULL;
	unsigned int uCLIndexHit;
	StuffObjBase* pStuffObjHit = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	
	CMemFuncPack mfpkCancelLBtnDownFlag( this, &CStuffObjLinkAddr::_CancelLBtnDownFlag );
	ptInClient.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptInClient.y = GET_Y_LPARAM( pWndMsg->m_lParam );
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) ) {
		return;
	}
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) ) {
		assert( FALSE );
		return;
	}
	//
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfoHit, &uCLIndexHit ) ) 
		return;
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( uCLIndexHit, ptInCanvas.x, &pStuffObjHit ) )
		return;
	if ( !pStuffObjHit ) {
		assert( FALSE );
		return;
	}
	if ( pStuffObjHit->GetId() != m_idStuffObj ) {
		return;
	}
	
	mfpkCancelLBtnDownFlag.Cancel();
	_SetLBtnDownFlag();
}

void CStuffObjLinkAddr::_CancelLBtnDownFlag() {
	m_uFlag &= ~SOLA_FLAG_LBTNDOWN;
}

void CStuffObjLinkAddr::_SetLBtnDownFlag() {
	m_uFlag |= SOLA_FLAG_LBTNDOWN;
}

BOOL CStuffObjLinkAddr::_IsLBtnDown() {
	return m_uFlag & SOLA_FLAG_LBTNDOWN;
}

void CStuffObjLinkAddr::_CancelMouseMoveInFlag() {
	m_uFlag &= ~SOLA_FLAG_MOUSEMOVE_IN;
}

void CStuffObjLinkAddr::_SetMouseMoveInFlag() {
	m_uFlag |= SOLA_FLAG_MOUSEMOVE_IN;
}

BOOL CStuffObjLinkAddr::_IsMouseMoveIn() {
	return m_uFlag & SOLA_FLAG_MOUSEMOVE_IN;
}

void CStuffObjLinkAddr::_On_WM_LBUTTONUP( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot ) {
	if ( !pWndMsg || !pEditorRoot || ( pWndMsg->m_message != WM_LBUTTONUP ) ) {
		assert( FALSE );
		return;
	}
	if ( !_IsLBtnDown() )
		return;
	CMemFuncPack mfpkCancelLBtnDownFlag( this, &CStuffObjLinkAddr::_CancelLBtnDownFlag );
	POINT ptInClient;
	POINT ptInCanvas;
	RECT rcViewInWnd;
	const CanvasLineInfo* pCLInfoHit = NULL;
	unsigned int uCLIndexHit;
	StuffObjBase* pStuffObjHit = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	
	ptInClient.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptInClient.y = GET_Y_LPARAM( pWndMsg->m_lParam );
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) ) {
		return;
	}
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) ) {
		assert( FALSE );
		return;
	}
	//
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfoHit, &uCLIndexHit ) ) 
		return;
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( uCLIndexHit, ptInCanvas.x, &pStuffObjHit ) )
		return;
	if ( !pStuffObjHit ) {
		assert( FALSE );
		return;
	}
	if ( pStuffObjHit->GetId() != m_idStuffObj )
		return;

	::ShellExecute(NULL, _T("open"), m_strTxtData.c_str(), NULL, NULL, SW_SHOWNORMAL);
}

void CStuffObjLinkAddr::_On_WM_MOUSEMOVE( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot ) {
	if ( !pWndMsg || !pEditorRoot || ( pWndMsg->m_message != WM_MOUSEMOVE ) ) {
		assert( FALSE );
		return;
	}
	POINT ptInClient;
	POINT ptInCanvas;
	RECT rcViewInWnd;
	const CanvasLineInfo* pCLInfoHit = NULL;
	unsigned int uCLIndexHit;
	StuffObjBase* pStuffObjHit = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	
	CMemFuncPack mfpkUpdateCursor( this, &CStuffObjLinkAddr::_CancelMouseMoveInFlag );
	ptInClient.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptInClient.y = GET_Y_LPARAM( pWndMsg->m_lParam );
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) ) {
		return;
	}
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) ) {
		assert( FALSE );
		return;
	}
	//
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfoHit, &uCLIndexHit ) ) 
		return;
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( uCLIndexHit, ptInCanvas.x, &pStuffObjHit ) )
		return;
	if ( !pStuffObjHit ) {
		assert( FALSE );
		return;
	}
	if ( pStuffObjHit->GetId() != m_idStuffObj )
		return;

	mfpkUpdateCursor.Cancel();
	_SetMouseMoveInFlag();
}

COLORREF GetLinkAddrTxtColor() {
	return RGB( 0, 114, 193 );
}


