#include "stdafx.h"
#include "CaretObjTxtSeg.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorController.h"
#include "HMEditorCfgParam.h"
#include "HMEditorMisc.h"
#include "StuffObjTxtSeg.h"
#include "StuffObjLineFeed.h"
#include "CmdInsertTxtDataToTxtSeg.h"
#include "CmdDeleteTxtDataInTxtSeg.h"
#include "CmdDeleteStuffObj.h"
#include <assert.h>
#include <string>
#include "tchar.h"
//
#ifndef DEFAULT_CARET_HEIGHT
#define DEFAULT_CARET_HEIGHT (16)
#endif //DEFAULT_CARET_HEIGHT
#ifndef KEYDOWN_FLAG
#define KEYDOWN_FLAG (0x8000)
#endif //KEYDOWN_FLAG
//
CaretObjTxtSeg::CaretObjTxtSeg( HMEditorRoot* pEditorRoot, unsigned int uXPosHitTest, unsigned int uStuffObjId, unsigned int uPosCharIndex, unsigned int uCLIndexWeak ) 
: CaretObjBase( pEditorRoot, uXPosHitTest )
, m_txtsegPosObj( uStuffObjId, uPosCharIndex, uCLIndexWeak )
/*, m_uStuffObjId( uStuffObjId )
, m_uPosCharIndex( uPosCharIndex )
, m_uCLIndexWeak( uCLIndexWeak )  */{
}

CaretObjTxtSeg::~CaretObjTxtSeg(){}

BOOL CaretObjTxtSeg::CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas ) {
	unsigned int uCLIndex;
	unsigned int uXPosCharLeft;
	unsigned int uStuffObjHeight;
	StuffObjBase* pStuffObjHit = NULL;
	unsigned int uCLTopPos;
	CanvasLineInfo* pCLInfo = NULL;

	if ( !m_txtsegPosObj.GetPosition( uCLIndex, uXPosCharLeft, uStuffObjHeight, m_pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
	if ( !pCLInfo ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->GetLineTopPositon( uCLIndex, uCLTopPos ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( m_txtsegPosObj.GetStuffObjId(), &pStuffObjHit ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	//
	uCaretHeightInCanvas = pStuffObjHit->GetHeight();
	ptCaretInCanvas.x = uXPosCharLeft;
	ptCaretInCanvas.y = uCLTopPos + pCLInfo->m_uHeight - uCaretHeightInCanvas;
	
	return TRUE;
}

BOOL CaretObjTxtSeg::_MoveStep( ENUMDIRECTIONTYPE eDirection ) {
	PosObjBase::ENUMDIRECTIONTYPE ePosDType;
	BOOL bSuccess = FALSE;
	unsigned int uCLIndex;
	unsigned int uXPosInCanvas;
	unsigned int uStuffObjHeight;

	switch ( eDirection )
	{
	case CaretObjBase::EDIRECTION_FORWARD:
		{
			ePosDType = PosObjBase::EDIRECTION_LEFT;
		}
		break;
	case CaretObjBase::EDIRECTION_BACKWORD:
		{
			ePosDType = PosObjBase::EDIRECTION_RIGHT;
		}
		break;
	default:
		{
			assert( FALSE );
			return FALSE;
		}
		break;
	}
	//
	bSuccess = m_txtsegPosObj.MoveStep( ePosDType, m_pEditorRoot );

	if ( !m_txtsegPosObj.GetPosition( uCLIndex, uXPosInCanvas, uStuffObjHeight, m_pEditorRoot ) ) {
		assert( FALSE );
	}
	
	m_uXPosHitTest = uXPosInCanvas;
	return bSuccess;
}

BOOL CaretObjTxtSeg::GetInsertPoint( unsigned int& uStuffObjIndexInsertPoint ) {
	if ( !m_pEditorRoot ) return FALSE;
	HMEditorData* pEditorData = NULL;
	StuffObjBase* pStuffObj = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	unsigned int uCurStuffObjIndex = 0;
	unsigned int uStuffObjCount = 0;

	pEditorData = m_pEditorRoot->m_pEditorData;
	if ( !pEditorData->GetStuffObjById( m_txtsegPosObj.GetStuffObjId(), &pStuffObj ) )
		return FALSE;
	assert( pStuffObj );
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObj;
	assert( pStuffObjTxtSeg );
	if ( !pEditorData->GetStuffObjIndex( pStuffObjTxtSeg->GetId(), uCurStuffObjIndex ) )
		return FALSE;
	uStuffObjCount = pEditorData->GetStuffObjCount();
	
	if ( m_txtsegPosObj.GetPosCharIndex() == 0 ) {
		uStuffObjIndexInsertPoint = uCurStuffObjIndex;
		return TRUE;
	} else if ( m_txtsegPosObj.GetPosCharIndex() == pStuffObjTxtSeg->m_containerCharWidth.size() ) {
		if ( uCurStuffObjIndex >= uStuffObjCount )
			return FALSE;
		uStuffObjIndexInsertPoint = uCurStuffObjIndex + 1;
		return TRUE;
	} else {
		return FALSE;
	}
	
	assert( FALSE );
	return FALSE;
}

PosObjBase* CaretObjTxtSeg::CreatePosObj() {
	return m_txtsegPosObj.Clone();
}

BOOL CaretObjTxtSeg::GetHitStuffObjId( unsigned int& uStuffObjId ) {
	uStuffObjId = m_txtsegPosObj.GetStuffObjId();
	return TRUE;
}

BOOL CaretObjTxtSeg::GetDeletePoint( unsigned int& uStuffObjIndex ) {
	if ( !m_pEditorRoot ) return FALSE;
	HMEditorData* pEditorData = NULL;
	StuffObjBase* pStuffObj = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	unsigned int uCurStuffObjIndex = 0;
	unsigned int uStuffObjCount = 0;
	unsigned int uCharCount = 0;

	pEditorData = m_pEditorRoot->m_pEditorData;
	if ( !pEditorData->GetStuffObjById( m_txtsegPosObj.GetStuffObjId(), &pStuffObj ) ) {
		assert( FALSE );
		return FALSE;
	}
	assert( pStuffObj );
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObj;
	assert( pStuffObjTxtSeg );
	if ( !pEditorData->GetStuffObjIndex( pStuffObjTxtSeg->GetId(), uCurStuffObjIndex ) )
		return FALSE;
	uStuffObjCount = pEditorData->GetStuffObjCount();
	if ( uStuffObjCount == 0 )
		return FALSE;
	uCharCount = pStuffObjTxtSeg->GetTxtData().length();
	if ( uCharCount == 0 ) {
		assert( FALSE );
		return FALSE;
	}
	//
	if ( m_txtsegPosObj.GetPosCharIndex() == uCharCount ) {
		if ( uCurStuffObjIndex + 1 >= uStuffObjCount )
			return FALSE;
		uStuffObjIndex = uCurStuffObjIndex + 1;
		return TRUE;
	} else if ( m_txtsegPosObj.GetPosCharIndex() == 0 ) {
		if ( uCharCount == 1 ) {
			uStuffObjIndex = uCurStuffObjIndex;
			return TRUE;
		}
		return FALSE;
	} else {
		return FALSE;
	}
	
	return FALSE;
}

BOOL CaretObjTxtSeg::GetBackPoint( unsigned int& uStuffObjIndex ) {
	if ( !m_pEditorRoot ) return FALSE;
	HMEditorData* pEditorData = NULL;
	StuffObjBase* pStuffObj = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	unsigned int uCurStuffObjIndex = 0;
	unsigned int uStuffObjCount = 0;

	pEditorData = m_pEditorRoot->m_pEditorData;
	if ( !pEditorData->GetStuffObjById( m_txtsegPosObj.GetStuffObjId(), &pStuffObj ) )
		return FALSE;
	assert( pStuffObj );
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObj;
	assert( pStuffObjTxtSeg );
	if ( !pEditorData->GetStuffObjIndex( pStuffObjTxtSeg->GetId(), uCurStuffObjIndex ) )
		return FALSE;
	uStuffObjCount = pEditorData->GetStuffObjCount();

	if ( m_txtsegPosObj.GetPosCharIndex() == 0 ) {
		if ( uCurStuffObjIndex == 0 )
			return FALSE;
		uStuffObjIndex = uCurStuffObjIndex - 1;
		return TRUE;
	} else if ( m_txtsegPosObj.GetPosCharIndex() == pStuffObjTxtSeg->m_containerCharWidth.size() ) {
		if ( uCurStuffObjIndex >= uStuffObjCount )
			return FALSE;
		if ( pStuffObjTxtSeg->m_strTxtData.length() == 1 ) {
			uStuffObjIndex = uCurStuffObjIndex;
			return TRUE; // just one char in CStuffObjTxtSeg Object.
		} else {
			return FALSE;
		}
	} else {
		return FALSE;
	}

	assert( FALSE );
	return FALSE;
}

void CaretObjTxtSeg::_On_WM_KEYDOWN( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag ) {
	switch ( wParam )
	{
	case VK_RETURN:
		{
			_On_WM_KEYDOWN_VK_RETURN( hWnd, message, wParam, lParam, plFlag );
		}
		break;
	case VK_BACK:
		{
			SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
			if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
				return;
			}
			StuffObjBase* pStuffObj = NULL;
			CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
			BOOL bSuccess;
			unsigned int uPoxCharBeginErase;
			int uDelCharCount = 1;

			if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( m_txtsegPosObj.GetStuffObjId(), &pStuffObj ) )
				return;
			pStuffObjTxtSeg = ( CStuffObjTxtSeg* )pStuffObj;
			uDelCharCount = 1;
			if ( m_txtsegPosObj.GetPosCharIndex() == 0 )
				return;
			uPoxCharBeginErase = m_txtsegPosObj.GetPosCharIndex() - uDelCharCount;
			//
			if ( uDelCharCount == pStuffObjTxtSeg->GetTxtData().length() ) {
				unsigned int uStuffObjIndex;
				CCmdDeleteStuffObj::ENUMOPERATIONTYPE eOpType = CCmdDeleteStuffObj::EOPTYPE_BACK;

				if ( m_pEditorRoot->m_pEditorData->GetStuffObjIndex( m_txtsegPosObj.GetStuffObjId(), uStuffObjIndex ) )
					bSuccess = m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeleteStuffObj >( m_pEditorRoot, uStuffObjIndex, eOpType );
				if ( bSuccess ) {
					if ( plFlag ) {
						*plFlag |= CARETOBJ_OWMFLAG_EATWNDMSG;
					}
				}
			} else {
				CCmdDeleteTxtDataInTxtSeg::ENUMOPERATIONTYPE eOpType = CCmdDeleteTxtDataInTxtSeg::EOPTYPE_BACK;
				unsigned int uStuffObjId;

				uStuffObjId = m_txtsegPosObj.GetStuffObjId();
				bSuccess = m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeleteTxtDataInTxtSeg >( m_pEditorRoot, uStuffObjId, uPoxCharBeginErase, uDelCharCount, eOpType );
				if ( bSuccess ) {
					if ( plFlag ) {
						*plFlag |= CARETOBJ_OWMFLAG_EATWNDMSG;
					}
				}
			}
		}
		break;
	case VK_DELETE:
		{
			SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
			if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
				return;
			}
			StuffObjBase* pStuffObj = NULL;
			CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
			BOOL bSuccess;
			unsigned int uPoxCharBeginErase;
			int uDelCharCount = 1;

			if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( m_txtsegPosObj.GetStuffObjId(), &pStuffObj ) )
				return;
			pStuffObjTxtSeg = ( CStuffObjTxtSeg* )pStuffObj;
			uDelCharCount = 1;
			uPoxCharBeginErase = m_txtsegPosObj.GetPosCharIndex();
			//
			if ( m_txtsegPosObj.GetPosCharIndex() >= pStuffObjTxtSeg->GetTxtData().length() )
				return; // m_uPosCharIndex at the last character tail.
			//
			if ( ( uPoxCharBeginErase == 0 ) 
				&& ( uDelCharCount == pStuffObjTxtSeg->GetTxtData().length() ) ) {
					unsigned int uStuffObjIndex;
					CCmdDeleteStuffObj::ENUMOPERATIONTYPE eOpType = CCmdDeleteStuffObj::EOPTYPE_DELETE;

					if ( m_pEditorRoot->m_pEditorData->GetStuffObjIndex( m_txtsegPosObj.GetStuffObjId(), uStuffObjIndex ) )
						bSuccess = m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeleteStuffObj >( m_pEditorRoot, uStuffObjIndex, eOpType );
					if ( bSuccess ) {
						if ( plFlag ) {
							*plFlag |= CARETOBJ_OWMFLAG_EATWNDMSG;
						}
					}
			} else if ( uPoxCharBeginErase + uDelCharCount <= pStuffObjTxtSeg->GetTxtData().length() ) {
				CCmdDeleteTxtDataInTxtSeg::ENUMOPERATIONTYPE eOpType = CCmdDeleteTxtDataInTxtSeg::EOPTYPE_DELETE;
				unsigned int uStuffObjId;

				uStuffObjId = m_txtsegPosObj.GetStuffObjId();
				bSuccess = m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeleteTxtDataInTxtSeg >( m_pEditorRoot, uStuffObjId, uPoxCharBeginErase, uDelCharCount, eOpType );
				if ( bSuccess ) {
					if ( plFlag ) {
						*plFlag |= CARETOBJ_OWMFLAG_EATWNDMSG;
					}
				}
			} else {
				return; 
			}
		}
		break;
	default:
		break;
	}
}

void CaretObjTxtSeg::_On_WM_KEYDOWN_VK_RETURN( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag ) {
	BOOL bSuccess = FALSE;
	CStuffObjLineFeed* pNewStuffObjLineFeed = NULL;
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
	
	pNewStuffObjLineFeed = new CStuffObjLineFeed( m_pEditorRoot->m_pEditorView->GetCanvas(), m_pEditorRoot->m_pEditorLayoutEngine );
	bSuccess = m_txtsegPosObj.InsertStuffObj( m_pEditorRoot, pNewStuffObjLineFeed );
	assert( bSuccess );
	if ( bSuccess ) {
		if ( plFlag ) {
			*plFlag |= CARETOBJ_OWMFLAG_EATWNDMSG;
		}
	} else {
		delete pNewStuffObjLineFeed;
		pNewStuffObjLineFeed = NULL;
	}
}

void CaretObjTxtSeg::_On_WM_CHAR( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag ) {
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
			return;  //skip 
		}
		break;
	default:
		{			
			TCHAR szData[2];
			BOOL bSuccess = FALSE;
			unsigned int uStuffObjId;
			unsigned int uPosCharIndex;

			SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
			if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
				return;
			}
			szData[ 0 ] = (TCHAR)wParam;
			szData[ 1 ] = _T('\0');
			uStuffObjId = m_txtsegPosObj.GetStuffObjId();
			uPosCharIndex = m_txtsegPosObj.GetPosCharIndex();
			bSuccess = m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdInsertTxtDataToTxtSeg >( m_pEditorRoot, uStuffObjId, uPosCharIndex, szData );
			if ( bSuccess ) {
				if ( plFlag ) {
					*plFlag |= CARETOBJ_OWMFLAG_EATWNDMSG;
				}
			}
		}
		break;
	}
}

void CaretObjTxtSeg::OnWndMsg( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag ) {
	switch ( message )
	{
	case WM_KEYDOWN:
		{
			_On_WM_KEYDOWN( hWnd, message, wParam, lParam, plFlag );
		}
		break;
	case WM_CHAR:
		{
			_On_WM_CHAR( hWnd, message, wParam, lParam, plFlag );
		}
		break;
	default:
		break;
	}

}
