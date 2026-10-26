#include "stdafx.h"
#include "HMEditorScrollable.h"
#include "HMScrollBar.h"
#include "HMEditorGateway.h"
#include "HMEditor.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorWndMsgSink.h"
#include "HMSBDefs.h"
#include "HMScrollBar.h"
#include "HMScrollBarImageAdaptorBase.h"
#include "CanvasMonitor.h"
#include "EditorWndMsgHook.h"
#include "CaretMonitor.h"
#include "funcpack.h"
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
#define HMESFLAG_NONE (0x00000000)
#define HMESFLAG_LBTNDOWN_ON_SCROLLBAR (0x00000001)
//
HMEditorScrollable::HMEditorScrollable()
: m_pEditor( new HMEditor() )
, m_pScrollBarV( new HMScrollBar( HMScrollBar::ESB_VERT ) )
, m_idCSCC( CSCCID_INVALID )
, m_idSPCC( SPCCID_INVALID )
, m_idSBLBDC( SBLBDCID_INVALID )
, m_idWMM( WMMID_INVALID )
, m_idCOCC( COCCID_INVALID )
, m_idVLTOCC( VLTOCCID_INVALID ) 
, m_uFlag( HMESFLAG_NONE )
, m_pCaretPosLast( NULL )
, m_uWheelScrollLines( 1 ) {
	_Init();
}

HMEditorScrollable::~HMEditorScrollable() {
	_UnInit();

}

WndMsgSinkBase* HMEditorScrollable::GetWndMsgSink() {
	return m_pEditor->GetWndMsgSink();
}

HMEditorGateway* HMEditorScrollable::GetGateway() {
	return m_pEditor->GetGateway();
}

void HMEditorScrollable::AttachWindow( HWND hWnd ) {
	m_pEditor->AttachWindow( hWnd );
	m_pScrollBarV->AttachWindow( hWnd );
}

void HMEditorScrollable::Move( int X, int Y, int nWidth, int nHeight ) {
	unsigned int uScrollBarWidthRaw;
	
	// move m_pEditor and m_pScrollBarV
	if ( m_pScrollBarV->IsVisible() )
	{
		uScrollBarWidthRaw = m_pScrollBarV->GetWidthRaw();
		if ( nWidth > uScrollBarWidthRaw ) {
			m_pScrollBarV->Move( X + nWidth - uScrollBarWidthRaw, Y, uScrollBarWidthRaw, nHeight );
			m_pEditor->Move( X, Y, nWidth - uScrollBarWidthRaw, nHeight );
		} else {
			m_pScrollBarV->Move( X, Y, uScrollBarWidthRaw - nWidth, nHeight );
			m_pEditor->Move( X, Y, 0, nHeight );
		}
	} else {
		m_pEditor->Move( X, Y, nWidth, nHeight );
	}

}

void HMEditorScrollable::GetRect( RECT& rect ) {
	RECT rcEditor;
	RECT rcScrollBarV;

	if ( m_pScrollBarV->IsVisible() ) {
		m_pEditor->GetRect( rcEditor );
		m_pScrollBarV->GetRect( rcScrollBarV );

		::SetRect( &rect, rcEditor.left, rcEditor.top, rcScrollBarV.right, rcEditor.bottom ); 
	} else {
		m_pEditor->GetRect( rect );
	}
}

void HMEditorScrollable::UpdateView( HDC hDC, const RECT& rectInWnd ) {
	m_pEditor->UpdateView( hDC, rectInWnd );
	if ( m_pScrollBarV->IsVisible() )
		m_pScrollBarV->Draw( hDC, rectInWnd );
}

void HMEditorScrollable::_Init() {
	if ( !SystemParametersInfo (SPI_GETWHEELSCROLLLINES, 0, &m_uWheelScrollLines, 0) ) {
		m_uWheelScrollLines = 3;
	}

	//
	m_pScrollBarV->SetVisible( FALSE );
	m_idSPCC = m_pScrollBarV->RegSPCCItem( SBCurPosChangeCallback, this );
	//
	m_idSBLBDC = m_pScrollBarV->RegSBLBDCItem( SBLBtnDownCallback, this );
	//
	m_idCSCC = m_pEditor->GetGateway()->RegCSCCItem( CanvasSizeChangeCallback, this );
	//
	m_idWMM = m_pEditor->GetGateway()->RegWMMItem( WndMsgMonitorCallback, this );
	//
	m_idCOCC = m_pEditor->GetGateway()->RegCOCCItem( CaretObjPosChangingCallback, this );
	//
	m_idVLTOCC = m_pEditor->GetGateway()->RegVLTOCCItem( ViewLTOriginChangeCallback, this );
}

void HMEditorScrollable::_UnInit() {

	m_pEditor->GetGateway()->UnRegVLTOCCItem( m_idVLTOCC );
	// 
	m_pEditor->GetGateway()->UnRegCOCCItem( m_idCOCC );
	//
	m_pEditor->GetGateway()->UnRegWMMItem( m_idWMM );
	//
	m_pEditor->GetGateway()->UnRegCSCCItem( m_idCSCC );
	//
	m_pScrollBarV->UnRegSPCCItem( m_idSPCC );
	//
	m_pScrollBarV->UnRegSBLBDCItem( m_idSBLBDC );
	if ( m_pScrollBarV )
		delete m_pScrollBarV;
	m_pScrollBarV = NULL;
	//
	if ( m_pEditor )
		delete m_pEditor;
	m_pEditor = NULL;
	// 
	if ( m_pCaretPosLast )
		delete m_pCaretPosLast;
	m_pCaretPosLast = NULL;
}

void HMEditorScrollable::SetWheelScrollLines( unsigned int uScrollLines ) {
	m_uWheelScrollLines = uScrollLines;
}

HMScrollBarImageAdaptorBase* HMEditorScrollable::SetScrollBarImageAdaptor( HMScrollBarImageAdaptorBase* pImageAdaptorNew ) {
	HMScrollBarImageAdaptorBase* pImageAdaptorOld = NULL;

	pImageAdaptorOld = m_pScrollBarV->SetImageAdaptor( pImageAdaptorNew );
	if ( pImageAdaptorNew ) {
		unsigned int uWidthRaw;
		unsigned int uBtnStartThick;
		unsigned int uBtnEndThick;

		if ( pImageAdaptorNew->CalcWidthRaw( uWidthRaw ) ) {
			m_pScrollBarV->SetWidthRaw( uWidthRaw );
		}
		if ( pImageAdaptorNew->CalcBtnStartThick( uBtnStartThick ) ) {
			m_pScrollBarV->SetBtnStartThick( uBtnStartThick );
		}
		if ( pImageAdaptorNew->CalcBtnEndThick( uBtnEndThick ) ) {
			m_pScrollBarV->SetBtnEndThick( uBtnEndThick );
		}
		
	}
	
	return pImageAdaptorOld;
}

void HMEditorScrollable::_FoldScrollBar() {
	if ( !m_pScrollBarV->IsVisible() ) {
		assert( FALSE );
		return;
	}
	RECT rcViewInWnd;
	unsigned int uViewWidthNew;
	unsigned int uStuffObjTotalHeightCalc;
	unsigned int uScrollBarWidthRaw;
	unsigned int uHeightView;

	m_pEditor->GetRect( rcViewInWnd );
	uHeightView = rcViewInWnd.bottom - rcViewInWnd.top;
	uScrollBarWidthRaw = m_pScrollBarV->GetWidthRaw();
	//
	uViewWidthNew = rcViewInWnd.right - rcViewInWnd.left + uScrollBarWidthRaw;
	if ( !m_pEditor->GetGateway()->CalcAllStuffObjTotalHeight( uViewWidthNew, uStuffObjTotalHeightCalc ) ) {
		assert( FALSE );
		return;
	}
	if ( uStuffObjTotalHeightCalc > uHeightView ) {
		// if this occurs, means still need scrollbar, so don't remove scrollbar.
		return;
	}

	// adjust some, hide scrollbar, and extern inner editor width.
	m_pScrollBarV->SetVisible( FALSE );
	//
	m_pScrollBarV->Move( rcViewInWnd.right, rcViewInWnd.top, 0, (rcViewInWnd.bottom - rcViewInWnd.top) );
	m_pEditor->Move( rcViewInWnd.left, rcViewInWnd.top, uViewWidthNew, rcViewInWnd.bottom - rcViewInWnd.top );

	m_pEditor->Update2Wnd();
}

void HMEditorScrollable::_UnFoldScrollBar( BOOL bDrawScrollBar ) {
	if ( m_pScrollBarV->IsVisible() ) {
		assert( FALSE );
		return;
	}
	RECT rcViewInWnd;
	unsigned int uViewWidthNew;
	unsigned int uScrollBarWidthRaw;

	m_pEditor->GetRect( rcViewInWnd );
	uScrollBarWidthRaw = m_pScrollBarV->GetWidthRaw();
	//
	m_pScrollBarV->SetVisible( TRUE );
	// calc uViewWidthNew
	if ( rcViewInWnd.right - rcViewInWnd.left <= uScrollBarWidthRaw ) {
		uViewWidthNew = 0;
	} else {
		uViewWidthNew = rcViewInWnd.right - rcViewInWnd.left - uScrollBarWidthRaw;
	}

	//
	m_pScrollBarV->Move( rcViewInWnd.right - uScrollBarWidthRaw, rcViewInWnd.top, uScrollBarWidthRaw, ( rcViewInWnd.bottom - rcViewInWnd.top ) );
	m_pEditor->Move( rcViewInWnd.left, rcViewInWnd.top, uViewWidthNew, rcViewInWnd.bottom - rcViewInWnd.top );

	m_pEditor->Update2Wnd();

	if ( bDrawScrollBar )
		m_pScrollBarV->Update2Wnd();
}

void HMEditorScrollable::ViewLTOriginChangeCallback( void* pVLTOCCParam ) {
	HMEditorScrollable* pEditorScrollable = NULL;
	unsigned int uCurAllStuffObjTotalHeight;
	unsigned int uHeightView;
	RECT rcViewInWnd;
	POINT ptVLTOriginInCanvasCur;

	pEditorScrollable = (HMEditorScrollable*)pVLTOCCParam;
	ptVLTOriginInCanvasCur = pEditorScrollable->m_pEditor->GetGateway()->GetViewLTOriginInCanvas();
	pEditorScrollable->m_pEditor->GetRect( rcViewInWnd );
	if ( ( rcViewInWnd.left > rcViewInWnd.right )
		|| ( rcViewInWnd.top > rcViewInWnd.bottom ) ) {
			return;
	}
	uHeightView = rcViewInWnd.bottom - rcViewInWnd.top;
	uCurAllStuffObjTotalHeight = pEditorScrollable->m_pEditor->GetGateway()->GetCurAllStuffObjTotalHeight();

	if ( uCurAllStuffObjTotalHeight > uHeightView ) {
		pEditorScrollable->m_pScrollBarV->SetRange( 0, ( uCurAllStuffObjTotalHeight - uHeightView ) );
		pEditorScrollable->m_pScrollBarV->SetCurPos( ptVLTOriginInCanvasCur.y, FALSE, FALSE );
	} else {
		pEditorScrollable->m_pScrollBarV->SetRange( 0, 0 );
		pEditorScrollable->m_pScrollBarV->SetCurPos( 0, FALSE, FALSE );
	}

	pEditorScrollable->m_pScrollBarV->Update2Wnd();
}

void HMEditorScrollable::CanvasSizeChangeCallback( void* pCSCCParam ) {
	unsigned int uCurAllStuffObjTotalHeight = 0;
	RECT rcViewInWnd;
	HMEditorScrollable* pEditorScrollable = NULL;
	unsigned int uHeightView;
	unsigned int uScrollBarWidthRaw;
	unsigned int uBtnThumbThickCalc;
	POINT ptViewLTOriginInCanvas;
	//POINT ptViewLTOriginInCanvasNew;
	
	pEditorScrollable = ( HMEditorScrollable* )pCSCCParam;
	pEditorScrollable->m_pEditor->GetRect( rcViewInWnd );
	if ( ( rcViewInWnd.left > rcViewInWnd.right )
		|| ( rcViewInWnd.top > rcViewInWnd.bottom ) ) {
			return;
	}
	ptViewLTOriginInCanvas = pEditorScrollable->m_pEditor->GetGateway()->GetViewLTOriginInCanvas();
	uHeightView = rcViewInWnd.bottom - rcViewInWnd.top;
	uScrollBarWidthRaw = pEditorScrollable->m_pScrollBarV->GetWidthRaw();
	uCurAllStuffObjTotalHeight = pEditorScrollable->m_pEditor->GetGateway()->GetCurAllStuffObjTotalHeight();
	//
	if ( uCurAllStuffObjTotalHeight > uHeightView ) {
		// need scrollbar vertical
		if ( !pEditorScrollable->m_pScrollBarV->IsVisible() ) {
			pEditorScrollable->_UnFoldScrollBar();

			// need recalculate uCurAllStuffObjTotalHeight, after let's ScrollBar show.
			uCurAllStuffObjTotalHeight = pEditorScrollable->m_pEditor->GetGateway()->GetCurAllStuffObjTotalHeight();
		}
		// calculate thumb button thick
		if ( pEditorScrollable->_CalcBtnThumbThickV( uHeightView, uCurAllStuffObjTotalHeight, pEditorScrollable->m_pScrollBarV, uBtnThumbThickCalc ) ) {
			pEditorScrollable->m_pScrollBarV->SetBtnThumbThick( uBtnThumbThickCalc, FALSE );
		}
		// adjust current position in scrollbar.
		pEditorScrollable->m_pScrollBarV->SetRange( 0, ( uCurAllStuffObjTotalHeight - uHeightView ) );
		pEditorScrollable->m_pScrollBarV->SetCurPos( min( ptViewLTOriginInCanvas.y, ( uCurAllStuffObjTotalHeight - uHeightView ) ), FALSE, FALSE );
		// 
		pEditorScrollable->m_pScrollBarV->Update2Wnd();
	} else {
		// scrollbar useless now.
		if ( pEditorScrollable->m_pScrollBarV->IsVisible() ) {
			pEditorScrollable->_FoldScrollBar();
		}		
	}
}

BOOL HMEditorScrollable::_CalcBtnThumbThickV( unsigned int uViewHeight, unsigned int uAllStuffObjTotalHeight, HMScrollBar* pScrollBar, unsigned int& uBtnThumbThickCalc ) {
	if ( !pScrollBar ) return FALSE;
	RECT rcScrollBarV;
	unsigned int uBtnStartThick;
	unsigned int uBtnEndThick;

	pScrollBar->GetRect( rcScrollBarV );
	if ( rcScrollBarV.top > rcScrollBarV.bottom ) {
		return FALSE;
	}
	uBtnStartThick = pScrollBar->GetBtnStartThick();
	uBtnEndThick = pScrollBar->GetBtnEndThick();
	
	if ( uViewHeight > uAllStuffObjTotalHeight ) {
		if ( ( rcScrollBarV.bottom - rcScrollBarV.top ) <= ( uBtnStartThick + uBtnEndThick ) ) 
			return FALSE;
		uBtnThumbThickCalc = ( rcScrollBarV.bottom - rcScrollBarV.top ) - ( uBtnStartThick + uBtnEndThick );
	} else {
		if ( ( rcScrollBarV.bottom - rcScrollBarV.top ) <= ( uBtnStartThick + uBtnEndThick ) ) 
			return FALSE;
		uBtnThumbThickCalc = ( ( rcScrollBarV.bottom - rcScrollBarV.top ) - ( uBtnStartThick + uBtnEndThick ) ) * uViewHeight / uAllStuffObjTotalHeight;
	}
	
	return TRUE;
}

void HMEditorScrollable::CaretObjPosChangingCallback( const PosObjBase* pCaretPosOld, const PosObjBase* pCaretPosNew, void* pCOCCParam ) {
	HMEditorScrollable* pEditorScrollable = NULL;

	pEditorScrollable = ( HMEditorScrollable* )pCOCCParam;
	if ( !pEditorScrollable ) {
		assert( FALSE );
		return;
	}
	
	if ( pCaretPosNew ) {
		if ( pEditorScrollable->m_pCaretPosLast ) {
			delete pEditorScrollable->m_pCaretPosLast;
			pEditorScrollable->m_pCaretPosLast = NULL;
		}
		pEditorScrollable->m_pCaretPosLast = pCaretPosNew->Clone();
	}
	
}

void HMEditorScrollable::HMEditorWndMsg2SBWndMsg( const HMEditorWndMsg* pEditorWndMsg, HMSBWndMsg* pSBWndMsg ) {
	if ( !pEditorWndMsg || !pSBWndMsg ) {
		assert( FALSE );
		return;
	}
	pSBWndMsg->m_hWnd = pEditorWndMsg->m_hWnd;
	pSBWndMsg->m_message = pEditorWndMsg->m_message;
	pSBWndMsg->m_lParam = pEditorWndMsg->m_lParam;
	pSBWndMsg->m_wParam = pEditorWndMsg->m_wParam;
	pSBWndMsg->m_lRes = pEditorWndMsg->m_lRes;
	pSBWndMsg->m_bEatWndMsg = pEditorWndMsg->m_bEatWndMsg;
}  

void HMEditorScrollable::HMSBWndMsg2EditorWndMsg( const HMSBWndMsg* pSBWndMsg, HMEditorWndMsg* pEditorWndMsg ) {
	if ( !pSBWndMsg || !pEditorWndMsg ) {
		assert( FALSE );
		return;
	}
	pEditorWndMsg->m_hWnd = pSBWndMsg->m_hWnd;
	pEditorWndMsg->m_message = pSBWndMsg->m_message;
	pEditorWndMsg->m_lParam = pSBWndMsg->m_lParam;
	pEditorWndMsg->m_wParam = pSBWndMsg->m_wParam;
	pEditorWndMsg->m_lRes = pSBWndMsg->m_lRes;
	pEditorWndMsg->m_bEatWndMsg = pSBWndMsg->m_bEatWndMsg;
}

void HMEditorScrollable::WndMsgMonitorCallback( HMEditorWndMsg* pWndMsg, void* pWMMParam ) {
	HMEditorScrollable* pEditorScrollable = NULL;
	HMScrollBar* pScrollBarV = NULL;
	HMEditor* pEditorInner = NULL;
	HMSBWndMsg sbWndMsg;
	
	pEditorScrollable = (HMEditorScrollable*)pWMMParam;
	pEditorInner = pEditorScrollable->m_pEditor;
	pScrollBarV = pEditorScrollable->m_pScrollBarV;
	HMEditorWndMsg2SBWndMsg( pWndMsg, &sbWndMsg );

	if ( pScrollBarV ) {
		pScrollBarV->OnWndMsg( &sbWndMsg );
		if ( sbWndMsg.m_bEatWndMsg ) {
			HMSBWndMsg2EditorWndMsg( &sbWndMsg, pWndMsg );
			return;
		}
	}
	
	// for set caret back.
	switch ( sbWndMsg.m_message )
	{
	case WM_LBUTTONDOWN:
		{
			pEditorScrollable->_On_WM_LBUTTONDOWN( &sbWndMsg );
		}
		break;
	case WM_LBUTTONUP:
		{
			pEditorScrollable->_On_WM_LBUTTONUP( &sbWndMsg );
		}
		break;
	case WM_KILLFOCUS:
		{
			pEditorScrollable->_On_WM_KILLFOCUS( &sbWndMsg );
		}
		break;
	case WM_MOUSEWHEEL:
		{
			pEditorScrollable->_On_WM_MOUSEWHEEL( &sbWndMsg );
		}
		break;
	default:
		break;
	}
	
	HMSBWndMsg2EditorWndMsg( &sbWndMsg, pWndMsg );
}

void HMEditorScrollable::_On_WM_KILLFOCUS( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_KILLFOCUS ) {
		assert( FALSE );
		return;
	}
	if ( m_uFlag & HMESFLAG_LBTNDOWN_ON_SCROLLBAR ) {
		m_uFlag &= ~HMESFLAG_LBTNDOWN_ON_SCROLLBAR;
		if ( !m_pCaretPosLast ) 
			return; // when WM_LBUTTONDOWN, no caret in the editor. so needn't set it back.
		m_pEditor->GetGateway()->SetNewCaretPos( m_pCaretPosLast );
		// let HMEditorViewOriginEngine exit neutral gear.
		m_pEditor->GetGateway()->SetViewOriginEngineNeutralGear( FALSE );
	}
}

void HMEditorScrollable::_On_WM_LBUTTONUP( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_LBUTTONUP ) {
		assert( FALSE );
		return;
	}
	if ( m_uFlag & HMESFLAG_LBTNDOWN_ON_SCROLLBAR ) {
		m_uFlag &= ~HMESFLAG_LBTNDOWN_ON_SCROLLBAR;
		if ( m_pCaretPosLast ) {
			const PosObjBase* pPickPosForward = NULL;
			const PosObjBase* pPickPosBackward = NULL;

			if ( !m_pEditor->GetGateway()->GetPickRange( &pPickPosForward, &pPickPosBackward ) ) {
				// if current in pick success state. don't set caret object back.
				m_pEditor->GetGateway()->SetNewCaretPos( m_pCaretPosLast );
			}
		}
		// let HMEditorViewOriginEngine exit neutral gear.
		m_pEditor->GetGateway()->SetViewOriginEngineNeutralGear( FALSE );
	}
}

void HMEditorScrollable::_On_WM_LBUTTONDOWN( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_LBUTTONDOWN ) {
		assert( FALSE );
		return;
	}
	RECT rcScrollBar;
	POINT ptLBtnDown;
	PosObjBase* pPosObj = NULL;

	m_pScrollBarV->GetRect( rcScrollBar );
	ptLBtnDown.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptLBtnDown.y = GET_Y_LPARAM( pWndMsg->m_lParam );
	if ( ::PtInRect( &rcScrollBar, ptLBtnDown ) ) {
		assert( !( m_uFlag & HMESFLAG_LBTNDOWN_ON_SCROLLBAR ) );
		m_uFlag |= HMESFLAG_LBTNDOWN_ON_SCROLLBAR;
		// let HMEditorViewOriginEngine enter neutral gear.
		m_pEditor->GetGateway()->SetViewOriginEngineNeutralGear( TRUE );
	}
}

BOOL HMEditorScrollable::_IsOwnCaret() {
	PosObjBase* pCaretPosCur = NULL;

	if ( !m_pEditor->GetGateway()->CreateCurCaretPosObj( &pCaretPosCur ) ) {
		return FALSE;
	}
	if ( pCaretPosCur ) {
		delete pCaretPosCur;
		pCaretPosCur = NULL;
	} else {
		assert( FALSE );
	}
	return TRUE;
}

BOOL HMEditorScrollable::_IsDealMouseWheel() {
	HMEditorGateway* pEditorGateway = NULL;

	pEditorGateway = m_pEditor->GetGateway();
	if ( !pEditorGateway ) {
		assert( FALSE );
		return FALSE;
	}
	if ( pEditorGateway->HasFocusOwner( EFOCUSTYPE_WHEEL ) ) {
		if ( !pEditorGateway->IsFocusOwner( EFOCUSTYPE_WHEEL ) ) {
			return FALSE;
		}
	} else {
		if ( !_IsOwnCaret() ) {
			return FALSE;
		}
	}

	return TRUE;
}

void HMEditorScrollable::_On_WM_MOUSEWHEEL( HMSBWndMsg* pWndMsg ) {
	if ( !pWndMsg || pWndMsg->m_message != WM_MOUSEWHEEL ) {
		assert( FALSE );
		return;
	}
	int fwKeys;
	short zDelta;
	//TCHAR szMsg[200];
	int nLineNumMoveStep;

	if ( !_IsDealMouseWheel() ) 
		return;

	fwKeys = GET_KEYSTATE_WPARAM(pWndMsg->m_wParam);
	zDelta = GET_WHEEL_DELTA_WPARAM(pWndMsg->m_wParam);
	//
	
	if ( zDelta < 0 ) {
		nLineNumMoveStep = m_uWheelScrollLines;
	} else {
		nLineNumMoveStep = (-1)*(int)m_uWheelScrollLines;
	}
	m_pEditor->GetGateway()->MoveViewLines( nLineNumMoveStep );
	
}

void HMEditorScrollable::SBLBtnDownCallback( HMScrollBar* pScrollBar, ENUMSBDISTRICT eSBDistrict, void* pSBLBDCParam ) {
	if ( !pScrollBar || !pSBLBDCParam ) {
		assert( FALSE );
		return;
	}
	HMEditorScrollable* pEditorScrollable = NULL;
	
	pEditorScrollable = (HMEditorScrollable*)pSBLBDCParam;
	if ( pScrollBar != pEditorScrollable->m_pScrollBarV ) {
		assert( FALSE );
		return;
	}

	switch ( eSBDistrict )
	{
	case ESBDISTRICT_START_BUTTON:
		{
			pEditorScrollable->m_pEditor->GetGateway()->MoveViewLines( -1 );
		}
		break;
	case ESBDISTRICT_END_BUTTON:
		{
			pEditorScrollable->m_pEditor->GetGateway()->MoveViewLines( 1 );
		}
		break;
	case ESBDISTRICT_START_BLANK:
		{
			pEditorScrollable->m_pEditor->GetGateway()->MoveViewLines( -2 );
		}
		break;
	case ESBDISTRICT_END_BLANK:
		{
			pEditorScrollable->m_pEditor->GetGateway()->MoveViewLines( 2 );
		}
		break;
	case ESBDISTRICT_THUMB:
		{
			
		}
		break;
	default:
		break;
	}
}

void HMEditorScrollable::SBCurPosChangeCallback( HMScrollBar* pScrollBar, int nCurPos, void* pSPCCParam ) {
	if ( !pScrollBar || !pSPCCParam )
		return;
	HMEditorScrollable* pEditorScrollable = NULL;
	RECT rcViewInWnd;
	POINT ptViewLTOriginInCanvasOld;
	POINT ptViewLTOriginInCanvasNew;
	HMEditorGateway* pEditorGateway = NULL;
	int nPosStart;
	int nPosEnd;
	unsigned int uCurAllStuffObjTotalHeight;
	
	pEditorScrollable = ( HMEditorScrollable* )pSPCCParam;
	if ( pScrollBar != pEditorScrollable->m_pScrollBarV ) {
		assert( FALSE );
		return;
	}
	pScrollBar->GetRange( nPosStart, nPosEnd );
	pEditorGateway = pEditorScrollable->m_pEditor->GetGateway();
	//
	uCurAllStuffObjTotalHeight = pEditorGateway->GetCurAllStuffObjTotalHeight();
	pEditorScrollable->m_pEditor->GetRect( rcViewInWnd );
	ptViewLTOriginInCanvasOld = pEditorGateway->GetViewLTOriginInCanvas();
	// calculate ptViewLTOriginInCanvasNew
	if ( uCurAllStuffObjTotalHeight <= ( rcViewInWnd.bottom - rcViewInWnd.top ) ) {
		ptViewLTOriginInCanvasNew.x = ptViewLTOriginInCanvasOld.x;
		ptViewLTOriginInCanvasNew.y = 0;
	} else {
		if ( nPosEnd == nPosStart )
			return;
		ptViewLTOriginInCanvasNew.x = ptViewLTOriginInCanvasOld.x;
		//ptViewLTOriginInCanvasNew.y = ( uCurAllStuffObjTotalHeight - ( rcViewInWnd.bottom - rcViewInWnd.top ) ) * ( nCurPos - nPosStart ) / ( nPosEnd - nPosStart );
		ptViewLTOriginInCanvasNew.y = MulDiv( ( uCurAllStuffObjTotalHeight - ( rcViewInWnd.bottom - rcViewInWnd.top ) )
											, ( nCurPos - nPosStart )
											, ( nPosEnd - nPosStart ) );
	}
	pEditorGateway->SetViewLTOriginInCanvas( ptViewLTOriginInCanvasNew );
	
	pEditorScrollable->m_pEditor->Update2Wnd();
}