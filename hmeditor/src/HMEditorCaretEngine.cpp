#include "stdafx.h"
#include "HMEditorRoot.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorCfgParam.h"
#include "HMEditorPickEngine.h"
#include "HMEditorFocusHive.h"
#include "HMPhyCaret.h"
#include "CaretObjBase.h"
#include "CaretObjBegin.h"
#include "CaretObjStone.h"
#include "CaretObjTxtSeg.h"
#include "StuffObjTxtSeg.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include "HMEditorMisc.h"
#include <assert.h>
#include <deque>
//
#define KEYDOWN_FLAG (0x8000)
//
#define HMECEFLAG_NONE (0x00000000)
#define HMECEFLAG_NEUTRALGEAR (0x00000001)
//
#define DEFAULT_CARET_WIDTH (1)
#define DEFAULT_CARET_HEIGHT (16)
HMEditorCaretEngine::HMEditorCaretEngine( HMEditorRoot* pEditorRoot ) 
: m_pEditorRoot( pEditorRoot )
, m_pCurCaretPos( NULL )
, m_pPhyCaret( NULL )
, m_uFlag( HMECEFLAG_NONE )
, m_uEnterNeutralCount( 0 )
, m_bPhyCaretForceHidden( FALSE )
{}

HMEditorCaretEngine::~HMEditorCaretEngine() {
	//
	_ClearCurrentCaret();
	//
	if ( m_pPhyCaret )
		delete m_pPhyCaret;
	m_pPhyCaret = NULL;
}

// the host override: FALSE keeps the caret hidden even while this editor holds
// the keyboard focus; TRUE clears the override. The default rule needs no host
// call at all - a display-only editor never holds the keyboard focus, so its
// caret never blinks.
void HMEditorCaretEngine::SetPhyCaretVisible( BOOL bShow ) {
	m_bPhyCaretForceHidden = bShow ? FALSE : TRUE;
	_UpdateCaretPos();
}

BOOL HMEditorCaretEngine::IsPhyCaretVisible() {
	if ( !m_pPhyCaret )
		return FALSE;
	return m_pPhyCaret->IsVisible();
}

BOOL HMEditorCaretEngine::_IsPhyCaretWanted() {
	if ( m_bPhyCaretForceHidden )
		return FALSE;
	return FOCUSHIVE_INSTANCE->IsIAmHere( EFOCUSTYPE_KEYBOARD, m_pEditorRoot );
}

void HMEditorCaretEngine::UpdateCaretPos() {
	_UpdateCaretPos();
}

void HMEditorCaretEngine::EnterNeutralGear() {
	++m_uEnterNeutralCount;
	if ( !( m_uFlag & HMECEFLAG_NEUTRALGEAR ) ) {
		_SetNewCaretPos( NULL );
		m_uFlag |= HMECEFLAG_NEUTRALGEAR;
	}
}

void HMEditorCaretEngine::ExitNeutralGear() {
	assert( m_uFlag & HMECEFLAG_NEUTRALGEAR );
	if ( m_uEnterNeutralCount == 0 ) {
		assert( FALSE );
	} else {
		--m_uEnterNeutralCount;
	}

	if ( m_uEnterNeutralCount == 0 ) {
		if ( m_uFlag & HMECEFLAG_NEUTRALGEAR ) {
			m_uFlag &= ~HMECEFLAG_NEUTRALGEAR; // cancel HMECEFLAG_NEUTRALGEAR
		}
	}
}

void HMEditorCaretEngine::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORWNDMSGSINK_EVENT_MSG: 
		{
			_On_HMEDITORWNDMSGSINK_EVENT_MSG( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORCANVAS_EVENT_CANVASSIZE:
		{
			_On_HMEDITORCANVAS_EVENT_CANVASSIZE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJ:
		{
			_On_HMEDITORDATA_EVENT_INSERT_STUFFOBJ( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJS:
		{


			_On_HMEDITORDATA_EVENT_INSERT_STUFFOBJS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );

		}
		break;
	case HMEDITORDATA_EVENT_ERASING_STUFFOBJ:
		{
			_On_HMEDITORDATA_EVENT_ERASING_STUFFOBJ( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_ERASING_STUFFOBJS:
		{
			_On_HMEDITORDATA_EVENT_ERASING_STUFFOBJS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORPICKENGINE_EVENT_STATE_CHANGED:
		{
			_On_HMEDITORPICKENGINE_EVENT_STATE_CHANGED( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_BEGIN:
		{
			_On_HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_BEGIN( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_END:
		{
			_On_HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_END( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORVIEW_EVENT_ATTACHWINDOW:
		{
			_On_HMEDITORVIEW_EVENT_ATTACHWINDOW( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS:
		{
			_On_HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORCFGPARAM_EVENT_READONLY_CHANGE:
		{
			_On_HMEDITORCFGPARAM_EVENT_READONLY_CHANGE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void HMEditorCaretEngine::_On_HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	_UpdateCaretPos();
}

void HMEditorCaretEngine::_On_HMEDITORCFGPARAM_EVENT_READONLY_CHANGE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORCFGPARAM_EVENT_READONLY_CHANGE ) {
		assert( FALSE );
		return;
	}
	// entering read-only drops the caret at once - a disabled input box shows
	// no blinking caret. _SetNewCaretPos itself refuses carets while the flag
	// is set, so leaving read-only needs nothing here: the next click creates
	// one again.
	if ( pEventParam )
		_SetNewCaretPos( NULL );
}

void HMEditorCaretEngine::_On_HMEDITORVIEW_EVENT_ATTACHWINDOW( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	HWND hWndAttached;

	hWndAttached = ( HWND )pEventParam;
	if ( m_pPhyCaret ) {
		m_pPhyCaret->AttachToWnd( hWndAttached );
	}

}

void HMEditorCaretEngine::_On_HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_BEGIN( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_BEGIN ) {
		assert( FALSE );
		return;
	}


}

void HMEditorCaretEngine::_On_HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_END( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_END ) {
		assert( FALSE );
		return;
	}
	if ( !m_pPhyCaret || !m_pPhyCaret->IsVisible())
		return;
	HDC hWndDC = (HDC)pEventParam;
	RECT* pRectInWnd = (RECT*)pEventParam2;
	POINT ptInClient;
	HMPhyCaret::PosDescribe posPhyCaretCur;
	HMPhyCaret::ENUMPHYCARETSTATE ePhyCaretState;
	
	// check if caret in rect need update.
	if ( !m_pPhyCaret->GetCurPos( &posPhyCaretCur ) )
		return;
	ptInClient.x = posPhyCaretCur.m_nXPos;
	ptInClient.y = posPhyCaretCur.m_nYPos;
	if ( !::PtInRect( pRectInWnd, ptInClient ) )
		return; // if HMPhyCaret not in rect which need update to view. so skip it.
	//
	ePhyCaretState = m_pPhyCaret->GetCurState();
	switch ( ePhyCaretState )
	{
	case HMPhyCaret::EPHYCARET_STATE_BLACK:
		{
			RECT rcPhyCaretInWnd;

			rcPhyCaretInWnd.left = posPhyCaretCur.m_nXPos;
			rcPhyCaretInWnd.right = posPhyCaretCur.m_nXPos + posPhyCaretCur.m_nWidth;
			rcPhyCaretInWnd.top = posPhyCaretCur.m_nYPos;
			rcPhyCaretInWnd.bottom = posPhyCaretCur.m_nYPos + posPhyCaretCur.m_nHeight;
			::InvertRect( hWndDC, &rcPhyCaretInWnd );
		}
		break;
	case HMPhyCaret::EPHYCARET_STATE_WRITE:
		{
			// do nothing.
		}
		break;
	default:
		break;
	}
}

void HMEditorCaretEngine::_On_HMEDITORPICKENGINE_EVENT_STATE_CHANGED( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORPICKENGINE_EVENT_STATE_CHANGED ) {
		assert( FALSE );
		return;
	}
	HMEditorPickEngine::ENUMPICKSTATETYPE oldState;
	HMEditorPickEngine::ENUMPICKSTATETYPE newState;
	HMEditorPickEngine* pEditorPickEngine = NULL;

	pEditorPickEngine = ( HMEditorPickEngine* )m_pEditorRoot->m_pEditorPickEngine;
	oldState = ( HMEditorPickEngine::ENUMPICKSTATETYPE )pEventParam;
	newState = ( HMEditorPickEngine::ENUMPICKSTATETYPE )pEventParam2;
	
	switch ( newState )
	{
	case HMEditorPickEngine::EPICKSTATE_INIT:
		{
			const PosObjBase* pPosPickStart = NULL;
			const PosObjBase* pPosPickEnd = NULL;

			if ( oldState == newState )
				return;

			ExitNeutralGear();
			
			if ( pEditorPickEngine->GetPickRange( &pPosPickStart, &pPosPickEnd ) ) {
				CaretObjBase* pNewCaretObj = NULL;
				unsigned int uCLIndex;
				unsigned int uXPosInCanvas;
				unsigned int uStuffObjHeight;

				if ( !pPosPickStart->GetPosition( uCLIndex, uXPosInCanvas, uStuffObjHeight, m_pEditorRoot ) ) {
					assert( FALSE );
					return;
				}
				if ( !CreateCaretObj( m_pEditorRoot, uCLIndex, uXPosInCanvas, &pNewCaretObj ) ) {
					assert( FALSE );
					return;
				}
				_SetNewCaretPos( pNewCaretObj );
				
			} else {
				//if ( m_pLastCaretPos ) {
				//	_SetNewCaretPos( m_pLastCaretPos );
				//}
			}
		}
		break;
	case HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS:
		{

			if ( oldState == newState )
				return;

			if ( oldState == HMEditorPickEngine::EPICKSTATE_INIT )
				EnterNeutralGear();

		}
		break;
	case HMEditorPickEngine::EPICKSTATE_MOVE_STUFFOBJ:
		{

			
			if ( oldState == HMEditorPickEngine::EPICKSTATE_INIT )
				EnterNeutralGear();

		}
		break;
	default:
		break;
	}
}

void HMEditorCaretEngine::_ClearCurrentCaret() {
	if ( !m_pCurCaretPos )
		return;
	delete m_pCurCaretPos;
	m_pCurCaretPos = NULL;
	
	//::DestroyCaret();
	if ( m_pPhyCaret ) {
		m_pPhyCaret->SetVisible( FALSE );
	}
}

void HMEditorCaretEngine::SetNewCaretPos( CaretObjBase* pNewCaretObj ) {
	_SetNewCaretPos( pNewCaretObj );
}

void HMEditorCaretEngine::SetNewCaretPos( unsigned int uCLIndex, unsigned int uXPosHitTest ) {
	CaretObjBase* pNewCaretObj = NULL;

	if ( !CreateCaretObj( m_pEditorRoot, uCLIndex, uXPosHitTest, &pNewCaretObj ) ) {
		assert( FALSE );
		return;
	}

	_SetNewCaretPos( pNewCaretObj );
}

void HMEditorCaretEngine::_UpdateCaretPos() {
	if ( m_uFlag & HMECEFLAG_NEUTRALGEAR ) {
		return;
	}
	POINT ptCaretInCanvas;
	POINT ptCaretInWnd;
	unsigned int uCaretHeightInCanvas;
	unsigned int uCaretHeightInWnd;
	
	//
	Notify( HMEDITORCARETENGINE_EVENT_UPDATECARETPOS, (LPARAM)m_pCurCaretPos, 0 );

	//
	if ( !m_pCurCaretPos ) {
		assert( !m_pPhyCaret );
		if ( m_pPhyCaret ) {
			m_pPhyCaret->SetVisible( FALSE );
		}
		return;
	}

	if ( !m_pPhyCaret ) {
		assert( FALSE );
		return;
	}
	//
	if ( !m_pCurCaretPos->CalcPosition( ptCaretInCanvas, uCaretHeightInCanvas ) )
		return;

	// mark sure caret cannot be draw out of view.
	if ( !_CaretPosCanvas2View( ptCaretInCanvas, uCaretHeightInCanvas, ptCaretInWnd, uCaretHeightInWnd ) ) {
		if ( m_pPhyCaret->IsVisible() )
			m_pPhyCaret->SetVisible( FALSE );
		return; // if caret out of view, we needn't to show.
	}

	if ( uCaretHeightInWnd > 4 ) { // for looks good.
		m_pPhyCaret->MoveTo( ptCaretInWnd.x, ptCaretInWnd.y + 2, DEFAULT_CARET_WIDTH, uCaretHeightInWnd - 2 );
	} else {
		m_pPhyCaret->MoveTo( ptCaretInWnd.x, ptCaretInWnd.y, DEFAULT_CARET_WIDTH, uCaretHeightInWnd );
	}
	// the rule is re-applied on every caret move and (re)creation: the holder
	// blinks, everyone else does not, and a rebuilt caret object never comes
	// back on its own (the host used to have to hide it again after every
	// structural change)
	if ( _IsPhyCaretWanted() ) {
		if ( !m_pPhyCaret->IsVisible() )
			m_pPhyCaret->SetVisible( TRUE );
	} else {
		if ( m_pPhyCaret->IsVisible() )
			m_pPhyCaret->SetVisible( FALSE );
	}
}

void HMEditorCaretEngine::_SetNewCaretPos( CaretObjBase* pNewCaretPos ) {
	// a read-only editor has no caret: any new caret is dropped here and the
	// current one is cleared through the regular path below (the phy caret
	// goes with it). The neutral-gear bookkeeping is left alone - it belongs
	// to the pick engine's selection state.
	if ( m_pEditorRoot->m_pEditorCfgParam->IsReadOnly() ) {
		if ( pNewCaretPos && ( pNewCaretPos != m_pCurCaretPos ) )
			delete pNewCaretPos;
		pNewCaretPos = NULL;
	}

	if ( m_uFlag & HMECEFLAG_NEUTRALGEAR ) {
		if ( pNewCaretPos ) {
			if ( m_pCurCaretPos != pNewCaretPos ) {
				delete pNewCaretPos;
				pNewCaretPos = NULL;
			}
		}
		return;
	}

	//
	Notify( HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING, (LPARAM)m_pCurCaretPos, (LPARAM)pNewCaretPos );

	//
	if ( m_pCurCaretPos != pNewCaretPos ) {
		if ( m_pCurCaretPos ) {
			delete m_pCurCaretPos;
		}
		m_pCurCaretPos = pNewCaretPos;
	}
	//if ( m_pCurCaretPos != pNewCaretPos ) {
	//	if (  m_pCurCaretPos ) {
	//		if ( m_pCurCaretPos != m_pLastCaretPos ) {
	//			// need save to m_pLastCaretPos;
	//			if ( m_pLastCaretPos && ( m_pLastCaretPos != pNewCaretPos ) )
	//				delete m_pLastCaretPos;
	//			m_pLastCaretPos = m_pCurCaretPos;
	//		}
	//	}
	//	m_pCurCaretPos = pNewCaretPos;
	//}
	
	// check if need create or destroy caret.
	if ( m_pCurCaretPos ) {
		if ( !m_pPhyCaret ) {
			m_pPhyCaret = new HMPhyCaret();
			m_pPhyCaret->AttachToWnd( m_pEditorRoot->m_pEditorView->GetHWND() );
		}
	} else {
		if ( m_pPhyCaret ) {
			delete m_pPhyCaret;
			m_pPhyCaret = NULL;
		}
	}

	_UpdateCaretPos();
}

BOOL HMEditorCaretEngine::_CaretPosCanvas2View( const POINT& ptCaretInCanvas, unsigned int uHeightInCanvas, POINT& ptCaretInWnd, unsigned int& uHeightInWnd ) {
	POINT ptInClient;
	RECT rcViewInWnd;
	HMEditorCanvas* pEditorCanvas = NULL;
	int nYBottomInWnd;
	int nCaretBottomInWnd;
	int nCaretTopInWnd;

	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( !pEditorCanvas->PointCanvas2Client( ptCaretInCanvas, ptInClient ) )
		return FALSE;
	nYBottomInWnd = ptInClient.y + uHeightInCanvas;

	// check x position.
	if ( (ptInClient.x < rcViewInWnd.left) || ( ptInClient.x > rcViewInWnd.right ) )
		return FALSE;

	// check y position. get uCaretTopInWnd & uCaretBottomInWnd
	if ( ptInClient.y < rcViewInWnd.top ) {
		if ( nYBottomInWnd <= rcViewInWnd.top ) {
			return FALSE; 
		} 
		//
		nCaretTopInWnd = max( ptInClient.y, rcViewInWnd.top );
		nCaretBottomInWnd = min ( nYBottomInWnd, rcViewInWnd.bottom );
	} else if ( ptInClient.y < rcViewInWnd.bottom ) {
		nCaretTopInWnd = max( ptInClient.y, rcViewInWnd.top ); 
		nCaretBottomInWnd = min ( nYBottomInWnd, rcViewInWnd.bottom );
	} else {
		return FALSE;
	}
	// check
	if ( nCaretBottomInWnd <= nCaretTopInWnd )
		return FALSE;
	//
	ptCaretInWnd.x = ptInClient.x;
	ptCaretInWnd.y = nCaretTopInWnd;
	uHeightInWnd = nCaretBottomInWnd - nCaretTopInWnd;
	
	return TRUE;
}

void HMEditorCaretEngine::_On_HMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_ERASING_STUFFOBJS ) {
		assert( FALSE );
		return;
	}
	typedef std::deque< unsigned int > stuffobjid_container_type;
	stuffobjid_container_type* pContainerIdNeedErase;
	unsigned int uStuffObjId1stNeedErase;
	unsigned int uStuffObjIndex1stNeedErase;
	StuffObjBase* pStuffObj1stNeedErase = NULL;
	StuffObjBase* pStuffObjLastOne = NULL;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	CaretObjBase* pCaretObjNew = NULL;

	// 
	pContainerIdNeedErase = ( stuffobjid_container_type* )pEventParam;
	if ( !pContainerIdNeedErase ) {
		assert( FALSE );
		return;
	}

	//
	if ( pContainerIdNeedErase->size() == 0 )
		return;
	uStuffObjId1stNeedErase = (*pContainerIdNeedErase)[0];
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( uStuffObjId1stNeedErase, uStuffObjIndex1stNeedErase ) ) {
		assert( FALSE );
		return;
	}
	
	if ( uStuffObjIndex1stNeedErase == 0 ) {
		_SetNewCaretPos( new CaretObjBegin( m_pEditorRoot, 0 ) );
	} else {
		pStuffObj1stNeedErase = m_pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndex1stNeedErase );
		if ( !pStuffObj1stNeedErase || ( pStuffObj1stNeedErase->GetId() != uStuffObjId1stNeedErase ) ) {
			assert( FALSE );
			return;
		}
		if ( pStuffObj1stNeedErase->GetSSLInfoCount() == 0 ) {
			assert( FALSE );
			return;
		}
		pSSLInfo = pStuffObj1stNeedErase->GetSSLInfo( 0 );
		//
		pStuffObjLastOne = m_pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndex1stNeedErase - 1 );
		if ( !pStuffObjLastOne ) {
			assert( FALSE );
			return;
		}
		// set new caret position object.	
		if ( pStuffObjLastOne->GetSSLInfoCount() == 0 ) {
			assert( FALSE );
			return;
		}
		StuffSegmentLocationInfo* pSSLInfoLastOne = NULL;
		pSSLInfoLastOne = pStuffObjLastOne->GetSSLInfo( pStuffObjLastOne->GetSSLInfoCount() - 1 );
		if ( !pSSLInfoLastOne ) {
			assert( FALSE );
			return;
		}
		pCaretObjNew = pStuffObjLastOne->CreateCaretObj( pSSLInfoLastOne->m_uLineIndex, pSSLInfoLastOne->m_uPosStart + pSSLInfoLastOne->m_uSpace, m_pEditorRoot );
		if ( !pCaretObjNew ) {
			pCaretObjNew = new CaretObjStone( m_pEditorRoot, pSSLInfoLastOne->m_uPosStart + pSSLInfoLastOne->m_uSpace, pStuffObjLastOne->GetId(), CaretObjStone::ESIDETYPE_BACKWORD );
		}
		_SetNewCaretPos( pCaretObjNew );
	}
}

void HMEditorCaretEngine::_On_HMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	HMEditorData* pEditorData = (HMEditorData*)pSubject;
	StuffObjBase* pStuffObj = (StuffObjBase*)pEventParam;
	StuffObjBase* pStuffObjLast = NULL;
	unsigned int uStuffObjIndex;
	unsigned int uStuffObjCount;
	unsigned int uSSLInfoCount = 0;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	CaretObjBase* pCaretObj = NULL;
	
	assert( pStuffObj || pStuffObj->m_containerSLInfo.size() > 0 );
	if ( !pStuffObj || pStuffObj->m_containerSLInfo.size() == 0 )
		return;
	uStuffObjCount = pEditorData->GetStuffObjCount();
	if ( !pEditorData->_GetStuffObjIndex( pStuffObj, uStuffObjIndex ) )
		return;
	assert( uStuffObjIndex < uStuffObjCount );
	if ( uStuffObjIndex == 0 ) {
		if ( uStuffObjCount == 1 ) {
			_SetNewCaretPos( new CaretObjBegin( m_pEditorRoot, 0 ) );
		} else {
			StuffObjBase* pStuffObjNext = NULL;
			CaretObjBase* pNewCaretObj = NULL;
			
			pStuffObjNext = m_pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndex + 1 );
			assert( pStuffObjNext );
			if ( !pStuffObjNext )
				return;
			pNewCaretObj = pStuffObjNext->CreateCaretObj( 0, 0, m_pEditorRoot );
			if ( !pNewCaretObj ) {
				pNewCaretObj = new CaretObjStone( m_pEditorRoot, 0, pStuffObjNext->GetId(), CaretObjStone::ESIDETYPE_FORWARD );
			}
			_SetNewCaretPos( pNewCaretObj );
		}
		return;
	} else {
		pStuffObjLast = pEditorData->GetStuffObj( uStuffObjIndex - 1 );
		assert( pStuffObjLast );
		if ( !pStuffObjLast )
			return;
		uSSLInfoCount = pStuffObjLast->GetSSLInfoCount();
		assert( uSSLInfoCount > 0 );
		pSSLInfo = pStuffObjLast->GetSSLInfo( uSSLInfoCount - 1 );
		pCaretObj = pStuffObjLast->_CreateCaretObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, m_pEditorRoot );
		if ( !pCaretObj ) {
			pCaretObj = new CaretObjStone( m_pEditorRoot, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, pStuffObjLast->GetId(), CaretObjStone::ESIDETYPE_BACKWORD );
		}
		//
		_SetNewCaretPos( pCaretObj );
		return;
	}
}

void HMEditorCaretEngine::_On_HMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_INSERT_STUFFOBJS ) {
		assert( FALSE );
		return;
	}
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	stuffobj_container_type* pContainerStuffObj = NULL;
	unsigned int uIndexInsert;
	StuffObjBase* pStuffObjLastInsert = NULL;
	unsigned int uSSLInfoCount = 0;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	CaretObjBase* pCaretObj = NULL;
	
	pContainerStuffObj = ( stuffobj_container_type* )pEventParam;
	uIndexInsert = pEventParam2;
	if ( !pContainerStuffObj || ( pContainerStuffObj->size() == 0 ) ) {
		assert( FALSE );
		return;
	}
	// get pStuffObjLastInsert
	pStuffObjLastInsert = (*pContainerStuffObj)[ pContainerStuffObj->size() - 1 ];
	if ( !pStuffObjLastInsert ) {
		assert( FALSE );
		return;
	}
	// set new caret position object.
	uSSLInfoCount = pStuffObjLastInsert->GetSSLInfoCount();
	assert( uSSLInfoCount != 0 );
	if ( uSSLInfoCount == 0 ) 
		return;
	pSSLInfo = pStuffObjLastInsert->GetSSLInfo( uSSLInfoCount - 1 );
	pCaretObj = pStuffObjLastInsert->_CreateCaretObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, m_pEditorRoot );
	if ( !pCaretObj ) {
		 pCaretObj = new CaretObjStone( m_pEditorRoot, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, pStuffObjLastInsert->GetId(), CaretObjStone::ESIDETYPE_BACKWORD );
	}
	//
	_SetNewCaretPos( pCaretObj );
	
}

void HMEditorCaretEngine::_On_HMEDITORDATA_EVENT_INSERT_STUFFOBJ(  void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	StuffObjBase* pStuffObj = NULL;
	unsigned int uStuffObjIndex;
	unsigned int uSSLInfoCount = 0;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	CaretObjBase* pCaretObj = NULL;

	pStuffObj = (StuffObjBase*)pEventParam;
	assert( pStuffObj );
	uStuffObjIndex = pEventParam2;
	//
	uSSLInfoCount = pStuffObj->GetSSLInfoCount();
	assert( uSSLInfoCount != 0 );
	if ( uSSLInfoCount == 0 ) 
		return;
	pSSLInfo = pStuffObj->GetSSLInfo( uSSLInfoCount - 1 );
	pCaretObj = pStuffObj->_CreateCaretObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, m_pEditorRoot );
	if ( pCaretObj ) {
		_SetNewCaretPos( pCaretObj );
	} else {
		_SetNewCaretPos( new CaretObjStone( m_pEditorRoot, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, pStuffObj->GetId(), CaretObjStone::ESIDETYPE_BACKWORD ) );
	}
}

void HMEditorCaretEngine::_On_HMEDITORCANVAS_EVENT_CANVASSIZE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( !m_pCurCaretPos || !m_pEditorRoot->m_pEditorView->GetHWND() )
		return;
	unsigned int uStuffObjId;

	if ( !m_pCurCaretPos->GetHitStuffObjId( uStuffObjId ) )
		return;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->_IsStuffObjHere( uStuffObjId ) )
		return;
	
	_SetNewCaretPos( m_pCurCaretPos );
	return;
}

void HMEditorCaretEngine::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	HMEditorWndMsg* pWndMsg = (HMEditorWndMsg*)pEventParam;
	if ( !pWndMsg ) return;

	switch ( pWndMsg->m_message ) {
		case WM_LBUTTONDOWN:
			{
				_On_WM_LBUTTONDOWN( pWndMsg );
			}
			break;
		case WM_RBUTTONDOWN:
			{
				_On_WM_RBUTTONDOWN( pWndMsg );
			}
			break;
		case WM_KEYDOWN:
			{
				_On_WM_KEYDOWN( pWndMsg );
			}
			break;
		case WM_SETFOCUS:
			{
				_On_WM_SETFOCUS( pWndMsg );
			}
			break;
		case WM_KILLFOCUS:
			{
				_On_WM_KILLFOCUS( pWndMsg );
			}
			break;
		case WM_HMEDITOR_PHYCARET_BLINK1FRAME:
			{
				_On_WM_HMEDITOR_PHYCARET_BLINK1FRAME( pWndMsg );
			}
			break;
		case WM_HMEDITOR_PHYCARET_DRAW2ORIGIN:
			{
				_On_WM_HMEDITOR_PHYCARET_DRAW2ORIGIN( pWndMsg );
			}
			break;
		default:
			break;
	}
}

void HMEditorCaretEngine::_On_WM_HMEDITOR_PHYCARET_BLINK1FRAME( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_HMEDITOR_PHYCARET_BLINK1FRAME ) ) {
		assert( FALSE );
		return;
	}
	if ( (WPARAM)m_pPhyCaret != pWndMsg->m_wParam )
		return; // this message do not send to me, so skip it.

	if ( m_pPhyCaret ) {
		m_pPhyCaret->Blink1Frame();
	}
}

void HMEditorCaretEngine::_On_WM_HMEDITOR_PHYCARET_DRAW2ORIGIN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_HMEDITOR_PHYCARET_DRAW2ORIGIN ) ) {
		assert( FALSE );
		return;
	}
	if ( (WPARAM)m_pPhyCaret != pWndMsg->m_wParam )
		return; // this message isn't send to me, so skip it.

	if ( m_pPhyCaret ) {
		m_pPhyCaret->DrawCaretToOrigin();
	}
}

void HMEditorCaretEngine::_OnNavigationKeyDown( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	//
	switch ( wParam )
	{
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

void HMEditorCaretEngine::_On_VK_LEFT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	unsigned int uStuffObjIdHit;
	unsigned int uStuffObjIndexHit;
	StuffObjBase* pStuffObjLast = NULL;
	CaretObjBase* pNewCaretObj = NULL;
	unsigned int uXPosHitTest;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	POINT ptCaretInCanvas;
	unsigned int uCaretHeightInCanvas;
	unsigned int uYPosInCanvas;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLIndex;
	HMEditorPickEngine::ENUMPICKSTATETYPE ePickState;
	const PosObjBase* pPosObjPickForward = NULL;
	const PosObjBase* pPosObjPickBackward = NULL;
	unsigned int uCLIndexPosPickForward;
	unsigned int uXPosHitTestPickForward;
	unsigned int uStuffObjHeightPickForward;
	
	if ( !m_pCurCaretPos ) {
		// check if need cancel pick state, then set new caret position.
		ePickState = m_pEditorRoot->m_pEditorPickEngine->GetPickState();
		if ( ePickState != HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS )
			return;
		if ( m_pEditorRoot->m_pEditorPickEngine->IsInMousePickMode() )
			return;
		if ( !m_pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosObjPickForward, &pPosObjPickBackward ) ) {
			return;
		}
		//
		if ( !pPosObjPickForward->GetPosition( uCLIndexPosPickForward, uXPosHitTestPickForward, uStuffObjHeightPickForward, m_pEditorRoot ) ) {
			assert( FALSE );
			return;
		}
		//
		if ( !CreateCaretObj( m_pEditorRoot, uCLIndexPosPickForward, uXPosHitTestPickForward, &pNewCaretObj ) ) {
			assert( FALSE );
			return;
		}
		if ( !pNewCaretObj ) {
			assert( FALSE );
			return;
		}
		
		m_pEditorRoot->m_pEditorPickEngine->CancelPick();
		_SetNewCaretPos( pNewCaretObj );
		return;
	}
	//
	if ( !m_pCurCaretPos->CalcPosition( ptCaretInCanvas, uCaretHeightInCanvas ) )
		return;
	uYPosInCanvas = ptCaretInCanvas.y + uCaretHeightInCanvas/2;
	//uYPosInCanvas = ptCaretInCanvas.y;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uYPosInCanvas, &pCLInfo, &uCLIndex ) )
		return;
	assert( pCLInfo );
	if ( !pCLInfo ) 
		return;
		
	if ( m_pCurCaretPos->_MoveStep( CaretObjBase::EDIRECTION_FORWARD ) ) {
		Notify( HMEDITORCARETENGINE_EVENT_CARETOBJ_MOVE, (LPARAM)m_pCurCaretPos );
		_UpdateCaretPos();
		return;
	}

	// get pStuffObjLast.
	if ( !m_pCurCaretPos->GetHitStuffObjId( uStuffObjIdHit ) )
		return;
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( uStuffObjIdHit, uStuffObjIndexHit ) )
		return;
	if ( uStuffObjIndexHit == 0 )
		return; // it's the 1st stuff object, so cann't continue turn forward. 
	pStuffObjLast = m_pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndexHit - 1 );
	assert( pStuffObjLast );
	if ( !pStuffObjLast ) 
		return;

	// create pNewCaretObj
	pSSLInfo = pStuffObjLast->GetSSLInfo( pStuffObjLast->GetSSLInfoCount() - 1 );
	assert( pSSLInfo );
	if ( !pSSLInfo )
		return;
	uXPosHitTest = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
	pNewCaretObj = pStuffObjLast->_CreateCaretObj( pSSLInfo->m_uLineIndex, uXPosHitTest, m_pEditorRoot );
	if ( !pNewCaretObj ) {
		pNewCaretObj = new CaretObjStone( m_pEditorRoot, uXPosHitTest, pStuffObjLast->GetId(), CaretObjStone::ESIDETYPE_BACKWORD );
	}
	if ( !pNewCaretObj->_MoveStep( CaretObjBase::EDIRECTION_FORWARD ) ) {
		delete pNewCaretObj;
		pNewCaretObj = NULL;
		return;
	}
	_SetNewCaretPos( pNewCaretObj );
}

void HMEditorCaretEngine::_On_VK_RIGHT( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	unsigned int uStuffObjIdHit;
	unsigned int uStuffObjIndexHit;
	StuffObjBase* pStuffObjNext = NULL;
	CaretObjBase* pNewCaretObj = NULL;
	unsigned int uXPosHitTest;
	unsigned int uStuffObjCount;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	POINT ptCaretInCanvas;
	unsigned int uCaretHeightInCanvas;
	unsigned int uYPosInCanvas;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLIndex;
	const PosObjBase* pPosObjPickForward = NULL;
	const PosObjBase* pPosObjPickBackward = NULL;
	HMEditorPickEngine::ENUMPICKSTATETYPE ePickState;
	unsigned int uCLIndexPosPickBackward;
	unsigned int uXPosHitTestPickBackward;
	unsigned int uCLIndexNextStuffObjBegin;
	unsigned int uStuffObjHeightBackward;

	if ( !m_pCurCaretPos ) {
		// check if need cancel pick state, then set new caret position.
		ePickState = m_pEditorRoot->m_pEditorPickEngine->GetPickState();
		if ( ePickState != HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS )
			return;
		if ( m_pEditorRoot->m_pEditorPickEngine->IsInMousePickMode() )
			return;
		if ( !m_pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosObjPickForward, &pPosObjPickBackward ) ) {
			return;
		}
		//
		if ( !pPosObjPickBackward->GetPosition( uCLIndexPosPickBackward, uXPosHitTestPickBackward, uStuffObjHeightBackward, m_pEditorRoot ) ) {
			assert( FALSE );
			return;
		}
		//
		if ( !CreateCaretObj( m_pEditorRoot, uCLIndexPosPickBackward, uXPosHitTestPickBackward, &pNewCaretObj ) ) {
			assert( FALSE );
			return;
		}
		if ( !pNewCaretObj ) {
			assert( FALSE );
			return;
		}
		
		m_pEditorRoot->m_pEditorPickEngine->CancelPick();
		_SetNewCaretPos( pNewCaretObj );
		return;
	}
	if ( !m_pCurCaretPos->CalcPosition( ptCaretInCanvas, uCaretHeightInCanvas ) )
		return;
	uYPosInCanvas = ptCaretInCanvas.y + uCaretHeightInCanvas/2;
	//uYPosInCanvas = ptCaretInCanvas.y;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uYPosInCanvas, &pCLInfo, &uCLIndex ) )
		return;
	assert( pCLInfo );
	if ( !pCLInfo ) 
		return;
	
	if ( m_pCurCaretPos->_MoveStep( CaretObjBase::EDIRECTION_BACKWORD ) ) {
		Notify( HMEDITORCARETENGINE_EVENT_CARETOBJ_MOVE, (LPARAM)m_pCurCaretPos );
		_UpdateCaretPos();
		return;
	}
	uStuffObjCount = m_pEditorRoot->m_pEditorData->GetStuffObjCount();
	if ( 0 == uStuffObjCount )
		return; // no more stuff object at right hand.

	// get pStuffObjNext.
	if ( !m_pCurCaretPos->GetHitStuffObjId( uStuffObjIdHit ) )
		return;
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( uStuffObjIdHit, uStuffObjIndexHit ) )
		return;
	if ( uStuffObjIndexHit >= uStuffObjCount - 1 )
		return; // it's the 1st stuff object, so cann't continue turn backward. 
	pStuffObjNext = m_pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndexHit + 1 );
	assert( pStuffObjNext );
	if ( !pStuffObjNext ) 
		return;

	// create pNewCaretObj
	pStuffObjNext->GetBeginPos( uCLIndexNextStuffObjBegin, uXPosHitTest );
	pNewCaretObj = pStuffObjNext->_CreateCaretObj( uCLIndexNextStuffObjBegin, uXPosHitTest, m_pEditorRoot );
	if ( !pNewCaretObj ) {
		pNewCaretObj = new CaretObjStone( m_pEditorRoot, uXPosHitTest, pStuffObjNext->GetId(), CaretObjStone::ESIDETYPE_FORWARD );
	}
	if ( !pNewCaretObj->_MoveStep( CaretObjBase::EDIRECTION_BACKWORD ) ) {
		delete pNewCaretObj;
		pNewCaretObj = NULL;
		return;
	}
	_SetNewCaretPos( pNewCaretObj );
}

void HMEditorCaretEngine::_On_VK_UP( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	StuffObjBase* pStuffObjHit = NULL;
	CanvasLineInfo* pCLInfoUpLevel = NULL;
	CaretObjBase* pNewCaretObj = NULL;
	BOOL bHitStuffObj = FALSE;
	unsigned int uCLIndexUpLevel;
	unsigned int uXPosHitTest = 0;
	POINT ptCaretInCanvas;
	unsigned int uCaretHeightInCanvas;
	unsigned int uYPosInCanvas;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLIndex;
	HMEditorPickEngine::ENUMPICKSTATETYPE ePickState;
	const PosObjBase* pPosObjPickForward = NULL;
	const PosObjBase* pPosObjPickBackward = NULL;
	unsigned int uCLIndexPosPickForward;
	unsigned int uXPosHitTestPickForward;
	unsigned int uStuffObjHeightForward;

	if ( !m_pCurCaretPos ) {
		// check if need cancel pick state, then set new caret position.
		ePickState = m_pEditorRoot->m_pEditorPickEngine->GetPickState();
		if ( ePickState != HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS )
			return;
		if ( m_pEditorRoot->m_pEditorPickEngine->IsInMousePickMode() )
			return;
		if ( !m_pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosObjPickForward, &pPosObjPickBackward ) ) {
			return;
		}
		//
		if ( !pPosObjPickForward->GetPosition( uCLIndexPosPickForward, uXPosHitTestPickForward, uStuffObjHeightForward, m_pEditorRoot ) ) {
			assert( FALSE );
			return;
		}
		//
		if ( !CreateCaretObj( m_pEditorRoot, ( uCLIndexPosPickForward == 0 ) ? 0 : ( uCLIndexPosPickForward - 1 ), uXPosHitTestPickForward, &pNewCaretObj ) ) {
			assert( FALSE );
			return;
		}
		if ( !pNewCaretObj ) {
			assert( FALSE );
			return;
		}

		m_pEditorRoot->m_pEditorPickEngine->CancelPick();
		_SetNewCaretPos( pNewCaretObj );
		return;
	}
	if ( !m_pCurCaretPos->CalcPosition( ptCaretInCanvas, uCaretHeightInCanvas ) )
		return;
	uYPosInCanvas = ptCaretInCanvas.y + uCaretHeightInCanvas/2;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uYPosInCanvas, &pCLInfo, &uCLIndex ) )
		return;
	assert( pCLInfo );
	if ( !pCLInfo ) 
		return;
	
	if ( uCLIndex == 0 )
		return; // the caret object at the 1st canvas line. so cann't continue to go up level.
	uCLIndexUpLevel = uCLIndex - 1;
	// get pCLInfoUpLevel
	pCLInfoUpLevel = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndexUpLevel );
	assert( pCLInfoUpLevel );
	if ( !pCLInfoUpLevel )
		return;
	// get pStuffObjHit
	uXPosHitTest = m_pCurCaretPos->GetXPosHitTest();
	bHitStuffObj = m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uCLIndexUpLevel, uXPosHitTest, &pStuffObjHit );
	//
	if ( bHitStuffObj ) {
		assert( pStuffObjHit );
		if ( !pStuffObjHit )
			return;
		if ( !_CreateCaretObjOnStuffObj( m_pEditorRoot, pStuffObjHit, uCLIndexUpLevel, uXPosHitTest, &pNewCaretObj ) )
			return;
		assert( pNewCaretObj );
	} else {
		if ( !_CreateCaretObjAtCanvasLineEnd( m_pEditorRoot, uCLIndexUpLevel, uXPosHitTest, &pNewCaretObj ) )
			return;
		assert( pNewCaretObj );
	}

	assert( pNewCaretObj );
	_SetNewCaretPos( pNewCaretObj );
}

void HMEditorCaretEngine::_On_VK_DOWN( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	StuffObjBase* pStuffObjHit = NULL;
	CanvasLineInfo* pCLInfoDownLevel = NULL;
	CaretObjBase* pNewCaretObj = NULL;
	BOOL bHitStuffObj = FALSE;
	unsigned int uCLIndexDownLevel;
	unsigned int uXPosHitTest = 0;
	unsigned int uCLCount;
	POINT ptCaretInCanvas;
	unsigned int uCaretHeightInCanvas;
	unsigned int uYPosInCanvas;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLIndex;
	HMEditorPickEngine::ENUMPICKSTATETYPE ePickState;
	const PosObjBase* pPosObjPickForward = NULL;
	const PosObjBase* pPosObjPickBackward = NULL;
	unsigned int uCLIndexPosPickBackward;
	unsigned int uXPosHitTestPickBackward;
	unsigned int uCLIndexNewCaret;
	unsigned int uStuffObjHeightPickBackward;

	if ( !m_pCurCaretPos ) {
		// check if need cancel pick state, then set new caret position.
		ePickState = m_pEditorRoot->m_pEditorPickEngine->GetPickState();
		if ( ePickState != HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS )
			return;
		if ( m_pEditorRoot->m_pEditorPickEngine->IsInMousePickMode() )
			return;
		if ( !m_pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosObjPickForward, &pPosObjPickBackward ) ) {
			return;
		}
		//
		if ( !pPosObjPickBackward->GetPosition( uCLIndexPosPickBackward, uXPosHitTestPickBackward, uStuffObjHeightPickBackward, m_pEditorRoot ) ) {
			assert( FALSE );
			return;
		}
		uCLCount = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
		if ( uCLCount == 0 ) {
			assert( FALSE );
			return;
		}
		//
		uCLIndexNewCaret = ( uCLIndexPosPickBackward + 1 >= uCLCount ) ? ( uCLCount - 1 ) : ( uCLIndexPosPickBackward + 1 );
		if ( !CreateCaretObj( m_pEditorRoot, uCLIndexNewCaret, uXPosHitTestPickBackward, &pNewCaretObj ) ) {
			assert( FALSE );
			return;
		}
		if ( !pNewCaretObj ) {
			assert( FALSE );
			return;
		}

		m_pEditorRoot->m_pEditorPickEngine->CancelPick();
		_SetNewCaretPos( pNewCaretObj );
		return;
	}
	if ( !m_pCurCaretPos->CalcPosition( ptCaretInCanvas, uCaretHeightInCanvas ) )
		return;
	uYPosInCanvas = ptCaretInCanvas.y + uCaretHeightInCanvas/2;
	//uYPosInCanvas = ptCaretInCanvas.y;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uYPosInCanvas, &pCLInfo, &uCLIndex ) )
		return;
	assert( pCLInfo );
	if ( !pCLInfo ) 
		return;
	
	uCLCount = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	if ( uCLCount == 0 ) 
		return;
	if ( uCLIndex >= uCLCount - 1 )
		return; // the caret object at the 1st canvas line. so cann't continue to go up level.
	uCLIndexDownLevel = uCLIndex + 1;
	// get pCLInfoUpLevel
	pCLInfoDownLevel = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndexDownLevel );
	assert( pCLInfoDownLevel );
	if ( !pCLInfoDownLevel )
		return;
	// get pStuffObjHit
	uXPosHitTest = m_pCurCaretPos->GetXPosHitTest();
	bHitStuffObj = m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uCLIndexDownLevel, uXPosHitTest, &pStuffObjHit );
	//
	if ( bHitStuffObj ) {
		assert( pStuffObjHit );
		if ( !pStuffObjHit )
			return;
		if ( !_CreateCaretObjOnStuffObj( m_pEditorRoot, pStuffObjHit, uCLIndexDownLevel, uXPosHitTest, &pNewCaretObj ) )
			return;
		assert( pNewCaretObj );
	} else {
		if ( !_CreateCaretObjAtCanvasLineEnd( m_pEditorRoot, uCLIndexDownLevel, uXPosHitTest, &pNewCaretObj ) )
			return;
		assert( pNewCaretObj );
	}

	assert( pNewCaretObj );
	_SetNewCaretPos( pNewCaretObj );
}

void HMEditorCaretEngine::_On_VK_HOME( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	POINT ptCaretInCanvas;
	unsigned int uCaretHeightInCanvas;
	unsigned int uYPosInCanvas;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLIndex;
	unsigned int uStuffObjId1stInCL;
	unsigned int uSizeStuffObjInCL;
	StuffObjBase* pStuffObj1stInCL = NULL;
	CaretObjBase* pNewCaretObj = NULL;
	HMEditorPickEngine::ENUMPICKSTATETYPE ePickState;
	const PosObjBase* pPosObjPickForward = NULL;
	const PosObjBase* pPosObjPickBackward = NULL;
	unsigned int uCLIndexPosPickForward;
	unsigned int uXPosHitTestPickForward;
	unsigned int uStuffObjHeightPickForward;

	if ( !m_pCurCaretPos ) {

		// check if need cancel pick state, then set new caret position.
		ePickState = m_pEditorRoot->m_pEditorPickEngine->GetPickState();
		if ( ePickState != HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS )
			return;
		if ( m_pEditorRoot->m_pEditorPickEngine->IsInMousePickMode() )
			return;
		if ( !m_pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosObjPickForward, &pPosObjPickBackward ) ) {
			return;
		}
		//
		if ( !pPosObjPickForward->GetPosition( uCLIndexPosPickForward, uXPosHitTestPickForward, uStuffObjHeightPickForward, m_pEditorRoot ) ) {
			assert( FALSE );
			return;
		}
		//
		if ( !CreateCaretObj( m_pEditorRoot, uCLIndexPosPickForward, 0, &pNewCaretObj ) ) {
			assert( FALSE );
			return;
		}
		if ( !pNewCaretObj ) {
			assert( FALSE );
			return;
		}

		m_pEditorRoot->m_pEditorPickEngine->CancelPick();
		_SetNewCaretPos( pNewCaretObj );
		return;
	}
	if ( !m_pCurCaretPos->CalcPosition( ptCaretInCanvas, uCaretHeightInCanvas ) )
		return;
	uYPosInCanvas = ptCaretInCanvas.y + uCaretHeightInCanvas/2;
	//uYPosInCanvas = ptCaretInCanvas.y;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uYPosInCanvas, &pCLInfo, &uCLIndex ) )
		return;
	assert( pCLInfo );
	if ( !pCLInfo ) 
		return;
	// get pStuffObj1stInCL
	uSizeStuffObjInCL = pCLInfo->m_containerStuffObjId.size();
	if ( uSizeStuffObjInCL == 0 )
		return;
	uStuffObjId1stInCL = pCLInfo->m_containerStuffObjId[ 0 ];
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjId1stInCL, &pStuffObj1stInCL ) ) {
		assert( FALSE );
		return;
	}
	assert( pStuffObj1stInCL );
	if ( !pStuffObj1stInCL )
		return;
	//
	pNewCaretObj = pStuffObj1stInCL->CreateCaretObj( uCLIndex, 0, m_pEditorRoot );
	if ( !pNewCaretObj ) {
		if ( pStuffObj1stInCL->GetLength() == 0 ) {
			// now, i guess pStuffObj1stInCL is CStuffObjLineFeed.
			pNewCaretObj = new CaretObjStone( m_pEditorRoot, 0, pStuffObj1stInCL->GetId(), CaretObjStone::ESIDETYPE_BACKWORD );
		} else {
			pNewCaretObj = new CaretObjStone( m_pEditorRoot, 0, pStuffObj1stInCL->GetId(), CaretObjStone::ESIDETYPE_FORWARD );
		}
	}
	 
	_SetNewCaretPos( pNewCaretObj );
}

void HMEditorCaretEngine::_On_VK_END( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) {
	POINT ptCaretInCanvas;
	unsigned int uCaretHeightInCanvas;
	unsigned int uYPosInCanvas;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLIndex;
	unsigned int uStuffObjIdEndInCL;
	unsigned int uSizeStuffObjInCL;
	StuffObjBase* pStuffObjEndInCL = NULL;
	CaretObjBase* pNewCaretObj = NULL;
	HMEditorPickEngine::ENUMPICKSTATETYPE ePickState;
	const PosObjBase* pPosObjPickForward = NULL;
	const PosObjBase* pPosObjPickBackward = NULL;
	unsigned int uCLIndexPosPickBackward;
	unsigned int uXPosHitTestPickBackward;
	unsigned int uStuffObjHeightPickBackward;

	if ( !m_pCurCaretPos ) {

		// check if need cancel pick state, then set new caret position.
		ePickState = m_pEditorRoot->m_pEditorPickEngine->GetPickState();
		if ( ePickState != HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS )
			return;
		if ( m_pEditorRoot->m_pEditorPickEngine->IsInMousePickMode() )
			return;
		if ( !m_pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosObjPickForward, &pPosObjPickBackward ) ) {
			return;
		}
		//
		if ( !pPosObjPickBackward->GetPosition( uCLIndexPosPickBackward, uXPosHitTestPickBackward, uStuffObjHeightPickBackward, m_pEditorRoot ) ) {
			assert( FALSE );
			return;
		}
		pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndexPosPickBackward );
		if ( !pCLInfo ) {
			assert( FALSE );
			return;
		}
		//
		if ( !CreateCaretObj( m_pEditorRoot, uCLIndexPosPickBackward, pCLInfo->m_uEndPosition, &pNewCaretObj ) ) {
			assert( FALSE );
			return;
		}
		if ( !pNewCaretObj ) {
			assert( FALSE );
			return;
		}

		m_pEditorRoot->m_pEditorPickEngine->CancelPick();
		_SetNewCaretPos( pNewCaretObj );
		return;
	}
	if ( !m_pCurCaretPos->CalcPosition( ptCaretInCanvas, uCaretHeightInCanvas ) )
		return;
	uYPosInCanvas = ptCaretInCanvas.y + uCaretHeightInCanvas/2;
	//uYPosInCanvas = ptCaretInCanvas.y;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uYPosInCanvas, &pCLInfo, &uCLIndex ) )
		return;
	assert( pCLInfo );
	if ( !pCLInfo ) 
		return;
	uSizeStuffObjInCL = pCLInfo->m_containerStuffObjId.size();
	if ( uSizeStuffObjInCL == 0 )
		return;
	uStuffObjIdEndInCL = pCLInfo->m_containerStuffObjId[ uSizeStuffObjInCL - 1 ];
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjIdEndInCL, &pStuffObjEndInCL ) ) {
		assert( FALSE );
		return;
	}
	assert( pStuffObjEndInCL );
	if ( !pStuffObjEndInCL )
		return;
	//
	pNewCaretObj = pStuffObjEndInCL->CreateCaretObj( uCLIndex, pCLInfo->m_uEndPosition, m_pEditorRoot );
	if ( !pNewCaretObj ) {
		pNewCaretObj = new CaretObjStone( m_pEditorRoot, pCLInfo->m_uEndPosition, pStuffObjEndInCL->GetId(), CaretObjStone::ESIDETYPE_BACKWORD );
	}

	_SetNewCaretPos( pNewCaretObj );
}


void HMEditorCaretEngine::_On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_KEYDOWN ) )
		return;
	if ( !FOCUSHIVE_INSTANCE->IsIAmHere( EFOCUSTYPE_KEYBOARD, m_pEditorRoot ) )
		return; // i'm not the focus of keyboard.
	// rapid skip
	switch ( pWndMsg->m_wParam )
	{
	case VK_LEFT:
	case VK_UP:
	case VK_RIGHT:
	case VK_DOWN:
	case VK_HOME:
	case VK_END:
		{
			SHORT sKeyState = GetAsyncKeyStateOverride(VK_SHIFT );
			if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
				return; // when shift key down, skip it.
			}
			_OnNavigationKeyDown( pWndMsg->m_hWnd, pWndMsg->m_message, pWndMsg->m_wParam, pWndMsg->m_lParam );
		}
		break;
	default:
		return; //skip to bottom.
		break;
	}	
}

void HMEditorCaretEngine::_On_WM_SETFOCUS( HMEditorWndMsg* pWndMsg ) {
	if ( m_pPhyCaret ) {
		m_pPhyCaret->SetFocusState( TRUE );
	}
}

void HMEditorCaretEngine::_On_WM_KILLFOCUS( HMEditorWndMsg* pWndMsg ) {
	if ( m_pPhyCaret ) {
		m_pPhyCaret->SetFocusState( FALSE );
	}
}

void HMEditorCaretEngine::_On_WM_RBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_RBUTTONDOWN ) )
		return;
	RECT rcViewInWnd;
	POINT ptInClient;
	POINT ptInCanvas;
	HMEditorCanvas* pEditorCanvas = NULL;
	const CanvasLineInfo* pCLInfo = NULL;
	StuffObjBase* pStuffObjHit = NULL;
	CaretObjBase* pNewCaretPos = NULL;
	const StuffSegmentLocationInfo* pSSLInfo = NULL;

	// check if mouse hit point in view.
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	ptInClient.x = LOWORD(pWndMsg->m_lParam);
	ptInClient.y = HIWORD(pWndMsg->m_lParam);
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) ) {
		_SetNewCaretPos( NULL );
		return;
	}
	// get pCLInfo and uIndexCanvasLine
	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return;

	//
	if ( !CreateCaretObj( m_pEditorRoot, ptInCanvas, &pNewCaretPos ) ) {
		assert( FALSE );
		return;
	}
	assert( pNewCaretPos );
	//
	_SetNewCaretPos( pNewCaretPos );
}

void HMEditorCaretEngine::_On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_LBUTTONDOWN ) )
		return;
	RECT rcViewInWnd;
	POINT ptInClient;
	POINT ptInCanvas;
	HMEditorCanvas* pEditorCanvas = NULL;
	const CanvasLineInfo* pCLInfo = NULL;
	StuffObjBase* pStuffObjHit = NULL;
	CaretObjBase* pNewCaretPos = NULL;
	const StuffSegmentLocationInfo* pSSLInfo = NULL;

	// check if mouse hit point in view.
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	ptInClient.x = LOWORD(pWndMsg->m_lParam);
	ptInClient.y = HIWORD(pWndMsg->m_lParam);
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) ) {
		_SetNewCaretPos( NULL );
		return;
	}
	// get pCLInfo and uIndexCanvasLine
	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return;
	
	//
	if ( !CreateCaretObj( m_pEditorRoot, ptInCanvas, &pNewCaretPos ) ) {
		assert( FALSE );
		return;
	}
	assert( pNewCaretPos );
	//
	_SetNewCaretPos( pNewCaretPos );
}

BOOL HMEditorCaretEngine::CreateCaretObj( HMEditorRoot* pEditorRoot, unsigned int uCLIndex, unsigned int uXPosHitTest, CaretObjBase** ppCaretObj ) {
	if ( !pEditorRoot || !ppCaretObj ) 
		return FALSE;
	CaretObjBase* pNewCaretObj = NULL;
	StuffObjBase* pStuffObjHit = NULL;
		unsigned int uStuffObjCount = 0;

	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( uCLIndex, uXPosHitTest, &pStuffObjHit ) ) {
		uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
		if ( uStuffObjCount == 0 ) {
			pNewCaretObj = new CaretObjBegin( pEditorRoot, uXPosHitTest );
		} else {
			if ( !_CreateCaretObjAtCanvasLineEnd( pEditorRoot, uCLIndex, uXPosHitTest, &pNewCaretObj ) ) {
				assert( FALSE );
				return FALSE;
			}
		}
	} else {
		if ( !pStuffObjHit ) {
			assert( FALSE );
			return FALSE;
		}
		if ( !_CreateCaretObjOnStuffObj( pEditorRoot, pStuffObjHit, uCLIndex, uXPosHitTest, &pNewCaretObj ) ) {
			assert( FALSE );
			return FALSE;
		}
	}
	if ( !pNewCaretObj ) {
		assert( FALSE );
		return FALSE;
	}

	*ppCaretObj = pNewCaretObj;
	return TRUE;
}

BOOL HMEditorCaretEngine::CreateCaretObj( HMEditorRoot* pEditorRoot, const POINT& ptInCanvas, CaretObjBase** ppCaretObj ) {
	if ( !pEditorRoot || !ppCaretObj ) return FALSE;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLIndex = 0;
	unsigned int uCLCount = 0;
	StuffObjBase* pStuffObjHit = NULL;
	unsigned int uStuffObjCount = 0;
	CaretObjBase* pNewCaretObj = NULL;
	
	uCLCount = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	if ( uCLCount == 0 ) {
		assert( FALSE );
		return FALSE;
	}
	// get pCLInfo and uCLIndex.
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfo, &uCLIndex ) ) {
		pCLInfo = pEditorRoot->m_pEditorLayoutEngine->_GetEndLineInfo();
		uCLIndex = uCLCount - 1;
	}
	if ( !pCLInfo ) {
		assert( FALSE );
		return FALSE;
	}
	// get pNewCaretObj
	if ( !pEditorRoot->m_pEditorLayoutEngine->HitTest( uCLIndex, ptInCanvas.x, &pStuffObjHit ) ) {
		uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
		if ( uStuffObjCount == 0 ) {
			pNewCaretObj = new CaretObjBegin( pEditorRoot, ptInCanvas.x );
		} else {
			if ( !_CreateCaretObjAtCanvasLineEnd( pEditorRoot, uCLIndex, ptInCanvas.x, &pNewCaretObj ) ) {
				assert( FALSE );
				return FALSE;
			}
		}
	} else {
		if ( !pStuffObjHit ) {
			assert( FALSE );
			return FALSE;
		}
		if ( !_CreateCaretObjOnStuffObj( pEditorRoot, pStuffObjHit, uCLIndex, ptInCanvas.x, &pNewCaretObj ) ) {
			assert( FALSE );
			return FALSE;
		}
	}
	if ( !pNewCaretObj ) {
		assert( FALSE );
		return FALSE;
	}

	//
	*ppCaretObj = pNewCaretObj;
	return TRUE;
}

BOOL HMEditorCaretEngine::_CreateCaretObjOnStuffObj( HMEditorRoot* pEditorRoot, StuffObjBase* pStuffObj, unsigned int uCLIndex, unsigned int uXPosHitTest, CaretObjBase** ppCaretObj ) {
	if ( !pStuffObj || !ppCaretObj ) 
		return FALSE;
	CaretObjBase* pNewCaretObj = NULL;
	
	assert( pStuffObj );
	pNewCaretObj = pStuffObj->_CreateCaretObj( uCLIndex, uXPosHitTest, pEditorRoot );
	if ( !pNewCaretObj ) {
		const StuffSegmentLocationInfo* pSSLInfo = NULL;
		CaretObjStone::ENUMSIDETYPE eSideType;
		unsigned int uLenCalc;
		unsigned int uSSLIndex, uSSLCount;
		
		uSSLCount = pStuffObj->GetSSLInfoCount();
		uLenCalc = 0;
		for ( uSSLIndex = 0; uSSLIndex<uSSLCount; ++uSSLIndex ) {
			pSSLInfo = pStuffObj->GetSSLInfo( uSSLIndex );
			if ( pSSLInfo->m_uLineIndex < uCLIndex ) {
				uLenCalc += pSSLInfo->m_uSpace;
				continue;
			} 
			//
			if ( uXPosHitTest < pSSLInfo->m_uPosStart ) {
				uLenCalc += 0;
			} else if ( uXPosHitTest >= pSSLInfo->m_uPosStart ) {
				if ( uXPosHitTest < pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace )
					uLenCalc += uXPosHitTest - pSSLInfo->m_uPosStart;
				else
					uLenCalc += pSSLInfo->m_uSpace;
			}
			break;
		}

		eSideType = ( uLenCalc*2 >= pStuffObj->GetLength() ) ? CaretObjStone::ESIDETYPE_BACKWORD : CaretObjStone::ESIDETYPE_FORWARD;
		pNewCaretObj = new CaretObjStone( pEditorRoot, uXPosHitTest, pStuffObj->GetId(), eSideType );
	}
	//
	assert( pNewCaretObj );
	*ppCaretObj = pNewCaretObj;
	return TRUE;
}

BOOL HMEditorCaretEngine::_CreateCaretObjAtCanvasLineEnd( HMEditorRoot* pEditorRoot, unsigned int uCLIndex, unsigned int uXPosHitTest, CaretObjBase** ppCaretObj ) {
	if ( !ppCaretObj ) return FALSE;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLCount = 0;
	unsigned int uSizeStuffObjInCurLine = 0;
	unsigned int uStuffObjIdEnd = 0;
	StuffObjBase* pStuffObjEnd = NULL;
	CaretObjBase* pNewCaretObj = NULL;

	uCLCount = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	assert( uCLIndex < uCLCount );
	if ( uCLIndex == uCLCount )
		return FALSE;
	pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
	assert( pCLInfo );
	if ( !pCLInfo )
		return FALSE;
	uSizeStuffObjInCurLine = pCLInfo->m_containerStuffObjId.size();
	if ( uSizeStuffObjInCurLine == 0 ) {
		assert( uCLIndex == 0 );
		unsigned int uStuffObjCount;
		CanvasLineInfo* pCLInfoNext = NULL;
		unsigned int uStuffObjId1stInLine;
		unsigned int uSizeTmp;
		StuffObjBase* pStuffObj1stInNextLine = NULL;

		uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
		if ( uStuffObjCount == 0 ) {
			pNewCaretObj = new CaretObjBegin( pEditorRoot, uXPosHitTest );
		} else {
			assert( uCLCount > 0 );
			if ( uCLCount == 0 )
				return FALSE;
			pCLInfoNext = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex + 1 );
			assert( pCLInfoNext );
			if ( !pCLInfoNext )
				return FALSE;
			uSizeTmp = pCLInfoNext->m_containerStuffObjId.size();
			assert( uSizeTmp > 0 );
			if ( uSizeTmp == 0 )
				return FALSE;
			uStuffObjId1stInLine = pCLInfoNext->m_containerStuffObjId[ 0 ];
			if ( !pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjId1stInLine, &pStuffObj1stInNextLine ) ) {
				assert( FALSE );
				return FALSE;
			}
			assert( pStuffObj1stInNextLine );
			if ( !pStuffObj1stInNextLine )
				return FALSE;
			
			// may be it's CStuffObjLineFeed, so uCLIndex is right.
			pNewCaretObj = pStuffObj1stInNextLine->CreateCaretObj( uCLIndex, uXPosHitTest, pEditorRoot );
			if ( !pNewCaretObj ) {
				pNewCaretObj = pStuffObj1stInNextLine->CreateCaretObj( uCLIndex + 1, uXPosHitTest, pEditorRoot );
			}
			if ( !pNewCaretObj ) {
				pNewCaretObj = new CaretObjStone( pEditorRoot, uXPosHitTest, pStuffObj1stInNextLine->GetId(), CaretObjStone::ESIDETYPE_FORWARD );
			}
			assert( pNewCaretObj );
		}

	} else {
		uStuffObjIdEnd = pCLInfo->m_containerStuffObjId[ uSizeStuffObjInCurLine - 1 ];
		if ( !pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjIdEnd, &pStuffObjEnd ) ) {
			assert( FALSE );
			return FALSE;
		} else {
			assert( pStuffObjEnd );
			if ( !pStuffObjEnd )
				return FALSE;
			pNewCaretObj = pStuffObjEnd->_CreateCaretObj( uCLIndex, uXPosHitTest, pEditorRoot );
			if ( !pNewCaretObj ) {
				pNewCaretObj = new CaretObjStone( pEditorRoot, uXPosHitTest, uStuffObjIdEnd, CaretObjStone::ESIDETYPE_BACKWORD );
			}
		}
	}

	assert( pNewCaretObj );
	*ppCaretObj = pNewCaretObj;
	return TRUE;
}
