#include "stdafx.h"
#include "HMEditorWMPKeyboardInput.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorPickEngine.h"
#include "HMEditorController.h"
#include "HMEditorView.h"
#include "HMEditorData.h"
#include "HMEditorFocusHive.h"
#include "HMEditorCfgParam.h"
#include "HMEditorMisc.h"
#include "StuffObjTab.h"
#include "FontDepository.h"
#include "CaretObjBase.h"
#include "StuffObjLineFeed.h"
#include "StuffObjTxtSeg.h"
#include "CmdInsertStuffObjArray.h"
#include "CmdDeleteStuffObj.h"
#include "CmdDeletePickedObjs.h"
#include "funcpack.h"
#include "memfuncpack.h"
#include <assert.h>
//
#define KEYDOWN_FLAG (0x8000)
//
HMEditorWMPKeyboardInput::HMEditorWMPKeyboardInput( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ) {

}
HMEditorWMPKeyboardInput::~HMEditorWMPKeyboardInput() {

}

void HMEditorWMPKeyboardInput::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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

void HMEditorWMPKeyboardInput::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	HMEditorWndMsg* pWndMsg = NULL;

	pWndMsg = ( HMEditorWndMsg* )pEventParam;
	if ( !pWndMsg ) {
		assert( FALSE );
		return;
	}
	//
	switch ( pWndMsg->m_message )
	{
	case WM_CHAR:
		{
			_On_WM_CHAR( pWndMsg );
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

void HMEditorWMPKeyboardInput::_On_WM_CHAR( HMEditorWndMsg* pWndMsg ) {
	assert( pWndMsg->m_message == WM_CHAR );
	if ( !FOCUSHIVE_INSTANCE->IsIAmHere( EFOCUSTYPE_KEYBOARD, m_pEditorRoot ) )
		return; // i'm not the focus of keyboard.
	CaretObjBase* pCurCaretObj = NULL;
	HMEditorCaretEngine* pEditorCaretEngine = NULL;
	unsigned int uInsertPoint;
	HWND hWnd;
	DWORD wParam;
	DWORD lParam;

	hWnd = pWndMsg->m_hWnd;
	wParam = pWndMsg->m_wParam;
	lParam = pWndMsg->m_lParam;
	
	//
	switch ( wParam )
	{
	case VK_LBUTTON: // 0x01
	case VK_RBUTTON: // 0x02 
	case VK_CANCEL: // 0x03
	case VK_MBUTTON: // 0x04
#if(_WIN32_WINNT >= 0x0500)
	case VK_XBUTTON1: //       0x05    // NOT contiguous with L & RBUTTON
	case VK_XBUTTON2: //       0x06    // NOT contiguous with L & RBUTTON
#endif // _WIN32_WINNT >= 0x0500 
	case 0x07:
	case VK_BACK: // 0x08
	case VK_TAB: // 0x09
	case 0x0A:
	case 0x0B:
	case VK_CLEAR: // 0x0C
	case VK_RETURN: // 0x0D
	case 0x0E:
	case 0x0F:
	case VK_SHIFT: // 0x10
	case VK_CONTROL: // 0x11
	case VK_MENU: // 0x12
	case VK_PAUSE: // 0x13
	case VK_CAPITAL: // 0x14
	case VK_KANA: // 0x15
	case 0x16:
	case VK_JUNJA: // 0x17
	case VK_FINAL: // 0x18
	case VK_HANJA: // 0x19
	case 0x1A:
	case VK_ESCAPE: // 0x1B
	case VK_CONVERT: // 0x1C
	case VK_NONCONVERT: // 0x1D
	case VK_ACCEPT: // 0x1E
	case VK_MODECHANGE: // 0x1F
		{
			return;
		}
		break;
	default:
		{
			//
			TCHAR szData[2];
			CStuffObjTxtSeg* pNewStuffObj;
			std::basic_string< TCHAR > strData;
			HMEditorCanvas* pEditorCanvas = NULL;
			StuffObjBase* aryStuffObj[ 1 ];
			unsigned int uStuffObjCount;

			SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
			if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
				return;
			}
			// get uInsertPoint
			pEditorCaretEngine = m_pEditorRoot->m_pEditorCaretEngine;
			if ( !pEditorCaretEngine ) return;
			pCurCaretObj = pEditorCaretEngine->GetCurCaretObj();
			if ( !pCurCaretObj ) {
				//
				if ( m_pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_INIT )
					return;
				m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( m_pEditorRoot );
				//
				pCurCaretObj = pEditorCaretEngine->GetCurCaretObj();
				if ( !pCurCaretObj )
					return;
			}
			if ( !pCurCaretObj->GetInsertPoint( uInsertPoint ) )
				return;
			//
			szData[0] = (TCHAR)wParam;
			szData[1] = _T('\0');
			strData = szData;
			pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
			pNewStuffObj = new CStuffObjTxtSeg( strData, pEditorCanvas->GetCurFontId(), pEditorCanvas->GetTextColor(), pEditorCanvas );
			aryStuffObj[ 0 ] = pNewStuffObj;
			uStuffObjCount = 1;
			m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdInsertStuffObjArray >( m_pEditorRoot, uInsertPoint, aryStuffObj, uStuffObjCount );
		}
		break;
	}

}

void HMEditorWMPKeyboardInput::_On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !FOCUSHIVE_INSTANCE->IsIAmHere( EFOCUSTYPE_KEYBOARD, m_pEditorRoot ) )
		return; // i'm not the focus of keyboard.
	if ( !pWndMsg ) {
		return;
	}
	switch ( pWndMsg->m_wParam )
	{
	case VK_BACK:
		{
			_On_VK_BACK( pWndMsg );
		}
		break;
	case VK_DELETE:
		{
			_On_VK_DELETE( pWndMsg );
		}
		break;
	case VK_RETURN:
		{
			_On_VK_RETURN( pWndMsg );
		}
		break;
	case VK_TAB:
		{
			_On_VK_TAB( pWndMsg );
		}
		break;
	case VK_INSERT:
		{
			_On_VK_INSERT( pWndMsg );
		}
		break;
	default:
		{

		}
		break;
	}
}

void HMEditorWMPKeyboardInput::_On_VK_INSERT( HMEditorWndMsg* pWndMsg ) {
	SHORT sKeyState = GetAsyncKeyStateOverride(VK_SHIFT );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		HMEditorDoPaste( m_pEditorRoot );
	}
}

void HMEditorWMPKeyboardInput::_On_VK_TAB( HMEditorWndMsg* pWndMsg ) {
	BOOL bCtrlDown = FALSE;
	BOOL bRet = FALSE;
	CaretObjBase* pCurCaretObj = NULL;
	PosObjBase* pCurPosObj = NULL;
	StuffObjBase* pStuffObjHit = NULL;
	unsigned int uFontIdHit;

	SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
	bCtrlDown = ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG;
	pWndMsg->m_lRes = 0;
	pWndMsg->m_bEatWndMsg = TRUE;
	if ( bCtrlDown )
		return;

	//
	if ( m_pEditorRoot->m_pEditorPickEngine->GetPickState() != HMEditorPickEngine::EPICKSTATE_INIT ) {
		m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( m_pEditorRoot );
	}
	pCurCaretObj = pCurCaretObj = m_pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
	if ( !pCurCaretObj ) {
		assert( FALSE );
		return;
	}
	pCurPosObj = pCurCaretObj->CreatePosObj();
	if ( !pCurPosObj ) {
		assert( FALSE );
		return;
	}
	CFuncPack fpkDelCurPosObj( gfnDelAnyObj< PosObjBase >, pCurPosObj );
	//
	if ( !GetCurCaretHitTestFont( m_pEditorRoot, uFontIdHit ) ) {
		// same recipe as the canvas default font (HMEditorCanvas): ASCII
		// face name GDI can realize, explicit ClearType quality
		LOGFONT lFont;
		memset( &lFont, 0, sizeof(LOGFONT) );
		lFont.lfCharSet = DEFAULT_CHARSET;
		lFont.lfHeight = 22;
		lFont.lfQuality = CLEARTYPE_QUALITY;
		_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );

		uFontIdHit = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	}
	CMemFuncPack mfpkReleaseFontRef( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdHit );
	
	pCurPosObj->InsertStuffObj( m_pEditorRoot, new CStuffObjTab( uFontIdHit, m_pEditorRoot->m_pEditorView->GetCanvas() ) );
}

void HMEditorWMPKeyboardInput::_On_VK_RETURN( HMEditorWndMsg* pWndMsg ) {
	CStuffObjLineFeed* pNewStuffObj = NULL;
	StuffObjBase* aryStuffObj[ 1 ];
	unsigned int uStuffObjCount;
	HMEditorCaretEngine* pEditorCaretEngine = NULL;
	CaretObjBase* pCurCaretObj = NULL;
	unsigned int uInsertPoint;
	BOOL bCtrlDown = FALSE;

	SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
	bCtrlDown = ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG;
	if ( m_pEditorRoot->m_pEditorCfgParam->IsEnterNeedCtrl() ) {
		if ( !bCtrlDown )
			return;
	} else {
		if ( bCtrlDown )
			return;
	}

	// get uInsertPoint
	pEditorCaretEngine = m_pEditorRoot->m_pEditorCaretEngine;
	if ( !pEditorCaretEngine ) return;
	pCurCaretObj = pEditorCaretEngine->GetCurCaretObj();
	if ( !pCurCaretObj ) {
		//
		if ( m_pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_INIT )
			return;
		m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( m_pEditorRoot );
		//
		pCurCaretObj = pEditorCaretEngine->GetCurCaretObj();
		if ( !pCurCaretObj )
			return;
	}
	if ( !pCurCaretObj->GetInsertPoint( uInsertPoint ) )
		return;
	//
	pNewStuffObj = new CStuffObjLineFeed( m_pEditorRoot->m_pEditorView->GetCanvas(), m_pEditorRoot->m_pEditorLayoutEngine );
	aryStuffObj[ 0 ] = pNewStuffObj;
	uStuffObjCount = 1;
	m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdInsertStuffObjArray >( m_pEditorRoot, uInsertPoint, aryStuffObj, uStuffObjCount );

}

void HMEditorWMPKeyboardInput::_On_VK_DELETE( HMEditorWndMsg* pWndMsg ) {
	CaretObjBase* pCurCaretObj = NULL;
	CaretObjBase* pNewCaretObj = NULL;
	HMEditorCaretEngine* pEditorCaretEngine = NULL;
	unsigned int uDeletePoint;
	CCmdDeleteStuffObj::ENUMOPERATIONTYPE eOpType;
	StuffObjBase* pStuffObjDelPoint = NULL;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	unsigned int uSSLInfoCount = 0;
	unsigned int uXPosInCanvas = 0;
	HWND hWnd;
	UINT message;
	DWORD wParam;
	DWORD lParam;

	hWnd = pWndMsg->m_hWnd;
	message = pWndMsg->m_message;
	wParam = pWndMsg->m_wParam;
	lParam = pWndMsg->m_lParam;
	//
	pEditorCaretEngine = m_pEditorRoot->m_pEditorCaretEngine;
	if ( !pEditorCaretEngine ) return;
	pCurCaretObj = pEditorCaretEngine->GetCurCaretObj();
	if ( !pCurCaretObj ) {
		if ( m_pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_INIT )
			return;
		m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( m_pEditorRoot );
		
		return;
	}
	if ( !pCurCaretObj->GetDeletePoint( uDeletePoint ) )
		return;
	pStuffObjDelPoint = m_pEditorRoot->m_pEditorData->GetStuffObj( uDeletePoint );
	assert( pStuffObjDelPoint );
	if ( !pStuffObjDelPoint ) {
		return;
	}
	// get pSSLInfo
	if ( pStuffObjDelPoint->GetSSLInfoCount() == 0 ) {
		assert( FALSE );
		return;
	}
	pSSLInfo = pStuffObjDelPoint->GetSSLInfo( 0 );
	// get uXPosInCanvas
	uXPosInCanvas = pSSLInfo->m_uPosStart;
	//
	pNewCaretObj = pStuffObjDelPoint->CreateCaretObj( pSSLInfo->m_uLineIndex, uXPosInCanvas, m_pEditorRoot );
	//
	if ( pNewCaretObj ) {
		LONG lFlag;

		// save pNewCaretObj
		m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );
		//
		lFlag = CARETOBJ_OWMFLAG_NONE;
		pNewCaretObj->OnWndMsg( hWnd, message, wParam, lParam, &lFlag );
		if ( lFlag & CARETOBJ_OWMFLAG_EATWNDMSG ) {
			// when a CStuffObjTxtSeg object connect the end of a CStuffObjPicBmp, when after deleting CStuffObjPicBmp, we
			// continue press Delete key, the error behavior is the whole string be deleted. now, just delete the 1st char 
			// in the string. so it's create, now!

			return; 
		}
	} 

	eOpType = CCmdDeleteStuffObj::EOPTYPE_DELETE;
	m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeleteStuffObj >( m_pEditorRoot, uDeletePoint, eOpType );

}

void HMEditorWMPKeyboardInput::_On_VK_BACK( HMEditorWndMsg* pWndMsg ) {
	CaretObjBase* pCurCaretObj = NULL;
	CaretObjBase* pNewCaretObj = NULL;
	HMEditorCaretEngine* pEditorCaretEngine = NULL;
	unsigned int uBackPoint;
	CCmdDeleteStuffObj::ENUMOPERATIONTYPE eOpType;
	StuffObjBase* pStuffObjBackPoint = NULL;
	unsigned int uSSLInfoCount = 0;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	unsigned int uXPosHitTest = 0;
	HWND hWnd;
	UINT message;
	DWORD wParam;
	DWORD lParam;

	hWnd = pWndMsg->m_hWnd;
	message = pWndMsg->m_message;
	wParam = pWndMsg->m_wParam;
	lParam = pWndMsg->m_lParam;
	//
	pEditorCaretEngine = m_pEditorRoot->m_pEditorCaretEngine;
	if ( !pEditorCaretEngine ) return;
	pCurCaretObj = pEditorCaretEngine->GetCurCaretObj();
	if ( !pCurCaretObj ) {
		if ( m_pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_INIT )
			return;
		m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( m_pEditorRoot );
		
		return;
	}
	if ( !pCurCaretObj->GetBackPoint( uBackPoint ) )
		return; 
	// get pSSLInfo
	pStuffObjBackPoint = m_pEditorRoot->m_pEditorData->GetStuffObj( uBackPoint );
	assert( pStuffObjBackPoint );
	if ( !pStuffObjBackPoint )
		return;
	uSSLInfoCount = pStuffObjBackPoint->GetSSLInfoCount();
	if ( uSSLInfoCount == 0 ) {
		assert( FALSE );
		return;
	}
	pSSLInfo = pStuffObjBackPoint->GetSSLInfo( uSSLInfoCount - 1 );
	assert( pSSLInfo );
	if ( !pSSLInfo )
		return;
	// get pNewCaretObj
	uXPosHitTest = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
	pNewCaretObj = pStuffObjBackPoint->CreateCaretObj( pSSLInfo->m_uLineIndex, uXPosHitTest, m_pEditorRoot );
	if ( pNewCaretObj ) {
		LONG lFlag;

		// save pNewCaretObj
		// MUST BE save pNewCaretObj to m_pEditorCaretEngine first, 
		// because in pNewCaretObj->OnWndMsg, will call m_pEditorCaretEngine->SetNewCaretPos 
		m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );
		//
		lFlag = CARETOBJ_OWMFLAG_NONE;
		pNewCaretObj->OnWndMsg( hWnd, message, wParam, lParam, &lFlag );
		if ( lFlag & CARETOBJ_OWMFLAG_EATWNDMSG ) {
			// when a CStuffObjTxtSeg object connect the end of a CStuffObjPicBmp, when after back CStuffObjPicBmp, we
			// continue press Backspace key, the error behavior is the whole string be deleted. now, just delete the last char 
			// in the string. so it's create, now!

			return; 
		}
	}

	eOpType = CCmdDeleteStuffObj::EOPTYPE_BACK;
	m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeleteStuffObj >( m_pEditorRoot, uBackPoint, eOpType );
}