#include "stdafx.h"
#include "HMEditorWMPIME.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorFocusHive.h"
#include "HMEditorMisc.h"
#include "HMEditorController.h"
#include "StuffObjTxtSeg.h"
#include "FontDepository.h"
#include "CaretObjBase.h"
#include "funcpack.h"
#include "memfuncpack.h"
#include <assert.h>
//
#define HMEWMPIMEFLAG_NONE (0x00000000)
#define HMEWMPIMEFLAG_ENTER_IMECOMPOSITION (0x00000001)
//
HMEditorWMPIME::HMEditorWMPIME( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot )
, m_uFlag( HMEWMPIMEFLAG_NONE ) {

}

HMEditorWMPIME::~HMEditorWMPIME() {

}

void HMEditorWMPIME::Update( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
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

void HMEditorWMPIME::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	if ( !FOCUSHIVE_INSTANCE->IsIAmHere( EFOCUSTYPE_KEYBOARD, m_pEditorRoot ) )
		return;
	HMEditorWndMsg* pWndMsg = NULL;

	pWndMsg = ( HMEditorWndMsg* )pEventParam;
	if ( !pWndMsg ) {
		assert( FALSE );
		return;
	}
	//
	switch ( pWndMsg->m_message )
	{
	case WM_IME_STARTCOMPOSITION:
		{
			_On_WM_IME_STARTCOMPOSITION( pWndMsg );
		}
		break;
	case WM_IME_COMPOSITION:
		{
			_On_WM_IME_COMPOSITION( pWndMsg );
		}
		break;
	case WM_IME_ENDCOMPOSITION:
		{
			_On_WM_IME_ENDCOMPOSITION( pWndMsg );
		}
		break;
	case WM_IME_NOTIFY:
		{
			_On_WM_IME_NOTIFY( pWndMsg );
		}
		break;
	case WM_IME_REQUEST:
		{	
			_On_WM_IME_REQUEST( pWndMsg );
		}
		break;
	default:
		break;
	}

} 

void HMEditorWMPIME::_On_WM_IME_STARTCOMPOSITION( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_IME_STARTCOMPOSITION ) {
		assert( FALSE );
		return;
	}
	MoveCandiateWindow2CaretPos( pWndMsg->m_hWnd );
	
}

void HMEditorWMPIME::_On_WM_IME_COMPOSITION( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_IME_COMPOSITION ) )
		return;
	HIMC hIMC;
	long lBufSize;
	long lCopied;
	byte* pBuf = NULL;

	//
	if ( !( m_uFlag & HMEWMPIMEFLAG_ENTER_IMECOMPOSITION ) ) {
		//m_pEditorRoot->m_pEditorCaretEngine->SetPhyCaretVisible( FALSE );
		m_uFlag |= HMEWMPIMEFLAG_ENTER_IMECOMPOSITION;
	}

	//
	hIMC = ImmGetContext(pWndMsg->m_hWnd);
	CFuncPack fpkReleaseContext( ImmReleaseContext, pWndMsg->m_hWnd, hIMC );
	lBufSize = ImmGetCompositionString( hIMC, GCS_COMPSTR, NULL, 0 );
	lBufSize += sizeof( WCHAR );
	pBuf = new byte[lBufSize];
	memset( pBuf, 0, lBufSize );
	CFuncPack fpkDelBuf( gfnDelArray< byte >, pBuf );
	lCopied = ImmGetCompositionString( hIMC, GCS_COMPSTR, pBuf, lBufSize );
	
	fpkReleaseContext.Do();
	MoveCandiateWindow2CaretPos( pWndMsg->m_hWnd );
}

void HMEditorWMPIME::_On_WM_IME_ENDCOMPOSITION( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_IME_ENDCOMPOSITION ) )
		return;
	if ( !( m_uFlag & HMEWMPIMEFLAG_ENTER_IMECOMPOSITION ) ) {
		assert( FALSE );
		return; 
	}
	//
	//m_pEditorRoot->m_pEditorCaretEngine->SetPhyCaretVisible( TRUE );
	m_uFlag &= ~HMEWMPIMEFLAG_ENTER_IMECOMPOSITION;

}

void HMEditorWMPIME::_On_WM_IME_REQUEST( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_IME_REQUEST ) {
		assert( FALSE );
		return;
	}
	
	switch ( pWndMsg->m_wParam )
	{
	case IMR_COMPOSITIONWINDOW:
		{
			::OutputDebugString( _T("Enter IMR_COMPOSITIONWINDOW\n") );
		}
		break;
	case IMR_CANDIDATEWINDOW:
		{
			::OutputDebugString( _T("Enter IMR_CANDIDATEWINDOW\n") );
		}
		break;
	case IMR_COMPOSITIONFONT:
		{
			::OutputDebugString( _T("Enter IMR_COMPOSITIONFONT\n") );
		}
		break;
	case IMR_RECONVERTSTRING:
		{
			::OutputDebugString( _T("Enter IMR_RECONVERTSTRING\n") );
		}
		break;
	case IMR_CONFIRMRECONVERTSTRING:
		{
			::OutputDebugString( _T("Enter IMR_CONFIRMRECONVERTSTRING\n") );
		}
		break;
	case IMR_QUERYCHARPOSITION:
		{
			::OutputDebugString( _T("Enter IMR_QUERYCHARPOSITION\n") );
		}
		break;
	case IMR_DOCUMENTFEED:
		{
			::OutputDebugString( _T("Enter IMR_DOCUMENTFEED\n") );
		}
		break;
	default:
		break;
	}
	
	
}

void HMEditorWMPIME::_On_WM_IME_NOTIFY( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_IME_NOTIFY ) {
		assert( FALSE );
		return;
	}
	
	switch ( pWndMsg->m_wParam )
	{
	case IMN_OPENCANDIDATE:
		{
			MoveCandiateWindow2CaretPos( pWndMsg->m_hWnd );
		}	 
		break;
	case 0x0000000F:
		{
			MoveCandiateWindow2CaretPos( pWndMsg->m_hWnd );
		}
		break;
	default:
		break;
	}
	
}

void HMEditorWMPIME::MoveCandiateWindow2CaretPos( HWND hWndRecvInput ) {
	HIMC hIMC;
	COMPOSITIONFORM posInfo;
	CaretObjBase* pCurCaretObj = NULL;
	POINT ptCaretInCanvas;
	POINT ptCaretInClient;
	unsigned int uCaretHeightInCanvas;
	const FontObject* pFontObjHit = NULL;
	unsigned int uFontId;
	unsigned int uFontIdZoomScale;
	LOGFONT lFontHit;

	pCurCaretObj = m_pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
	if ( !pCurCaretObj )
		return;
	if ( !pCurCaretObj->CalcPosition( ptCaretInCanvas, uCaretHeightInCanvas ) )
		return;
	if ( !m_pEditorRoot->m_pEditorView->GetCanvas()->PointCanvas2Client( ptCaretInCanvas, ptCaretInClient ) )
		return;

	hIMC = ImmGetContext( hWndRecvInput );
	CFuncPack fpkReleaseContext( ImmReleaseContext, hWndRecvInput, hIMC );

	//
	posInfo.dwStyle = CFS_POINT;
	posInfo.ptCurrentPos = ptCaretInClient;
	posInfo.ptCurrentPos.y += uCaretHeightInCanvas;
	ImmSetCompositionWindow( hIMC, &posInfo );

	////
	//CANDIDATEFORM candidateForm;
	//candidateForm.dwIndex = 0;
	//candidateForm.ptCurrentPos.x = ptCaretInClient.x;
	//candidateForm.ptCurrentPos.y = ptCaretInClient.y + uCaretHeightInCanvas - 16;// move up 16 pixel. because, it help input tip window looks like more close to caret.
	//candidateForm.dwStyle = CFS_CANDIDATEPOS; 
	//ImmSetCandidateWindow( hIMC, &candidateForm );

	//
	if ( !GetCurCaretHitTestFont( m_pEditorRoot, uFontId ) )
		return;
	CMemFuncPack mfpkReleaseFontRef( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontId );
	CreateZoomScaledFontId( m_pEditorRoot, uFontId, uFontIdZoomScale );
	CMemFuncPack mfpkReleaseZoomScaleFontRef( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdZoomScale );
	pFontObjHit = FONTDEPOSITORY_INSTANCE->GetFontObj( uFontIdZoomScale );
	if ( !pFontObjHit ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkReleaseFontRef2( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdZoomScale );
	pFontObjHit->GetLOGFONT( lFontHit );
	ImmSetCompositionFont( hIMC, &lFontHit );
}



