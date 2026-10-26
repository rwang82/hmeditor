#include "stdafx.h"
#include "HMEditorViewOriginEngine.h"
#include "HMEditorRoot.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorEventDefs.h"
#include "CaretObjBase.h"
#include "StuffObjBase.h"
#include <assert.h>
//
#define HMEVOEFLAG_NONE (0x00000000)
#define HMEVOEFLAG_NEUTRALGEAR (0x00000001)
//
HMEditorViewOriginEngine::HMEditorViewOriginEngine( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot )
, m_uFlag( HMEVOEFLAG_NONE )
, m_uEnterNeutralCount( 0 ) {

}

HMEditorViewOriginEngine::~HMEditorViewOriginEngine() {

}


BOOL HMEditorViewOriginEngine::IsInNeutralGear() {
	return m_uFlag & HMEVOEFLAG_NEUTRALGEAR;
}

void HMEditorViewOriginEngine::EnterNeutralGear() {
	++m_uEnterNeutralCount;
	if ( !( m_uFlag & HMEVOEFLAG_NEUTRALGEAR ) ) {
		m_uFlag |= HMEVOEFLAG_NEUTRALGEAR;
	}
}

void HMEditorViewOriginEngine::ExitNeutralGear() {
	assert( m_uFlag & HMEVOEFLAG_NEUTRALGEAR );
	if ( m_uEnterNeutralCount == 0 ) {
		assert( FALSE );
	} else {
		--m_uEnterNeutralCount;
	}

	if ( m_uEnterNeutralCount == 0 ) {
		if ( m_uFlag & HMEVOEFLAG_NEUTRALGEAR ) {
			m_uFlag &= ~HMEVOEFLAG_NEUTRALGEAR; // cancel HMECEFLAG_NEUTRALGEAR
		}
	}
}

void HMEditorViewOriginEngine::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORCARETENGINE_EVENT_UPDATECARETPOS:
		{
			_On_HMEDITORCARETENGINE_EVENT_UPDATECARETPOS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORCANVAS_EVENT_CANVASSIZE:
		{
			_On_HMEDITORCANVAS_EVENT_CANVASSIZE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORPICKENGINE_EVENT_SETPICKENDPOS:
		{
			_On_HMEDITORPICKENGINE_EVENT_SETPICKENDPOS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORPICKENGINE_EVENT_PICKENDPOS_MOVE:
		{
			_On_HMEDITORPICKENGINE_EVENT_PICKENDPOS_MOVE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void HMEditorViewOriginEngine::_On_HMEDITORPICKENGINE_EVENT_PICKENDPOS_MOVE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORPICKENGINE_EVENT_PICKENDPOS_MOVE ) {
		assert( FALSE );
		return;
	}
	PosObjBase* pPosPickEnd = (PosObjBase*)pEventParam;
	unsigned int uCLIndex;
	unsigned int uXPosInCanvas;
	POINT ptViewLTOriginInCanvasCur;
	POINT ptViewLTOriginInCanvasNew;
	unsigned int uCLTopPos;
	unsigned int uCLHeight;
	unsigned int uStuffObjHeight;
	CanvasLineInfo* pCLInfo = NULL;
	RECT rcViewInWnd;
	unsigned int uViewHeight;

	if ( !pPosPickEnd ) 
		return;
	if ( !pPosPickEnd->GetPosition( uCLIndex, uXPosInCanvas, uStuffObjHeight, m_pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	ptViewLTOriginInCanvasCur = m_pEditorRoot->m_pEditorView->GetCanvas()->GetViewLTOriginInCanvas();
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( ( rcViewInWnd.left > rcViewInWnd.right ) || ( rcViewInWnd.top > rcViewInWnd.bottom ) )
		return;
	uViewHeight = rcViewInWnd.bottom - rcViewInWnd.top;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->GetLineTopPositon( uCLIndex, uCLTopPos ) ) {
		assert( FALSE );
		return;
	}
	pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
	if ( !pCLInfo ) 
		return;
	uCLHeight = pCLInfo->m_uHeight;
	//
	if ( !_CalcNewViewLTOriginInCanvas( uCLTopPos, uCLHeight, ptViewLTOriginInCanvasNew ) )
		return;
	if ( 0 == memcmp( &ptViewLTOriginInCanvasCur, &ptViewLTOriginInCanvasNew, sizeof( POINT ) ) )
		return; // no change so skip it.

	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->SetViewLTOriginInCanvas( ptViewLTOriginInCanvasNew );
}

void HMEditorViewOriginEngine::_On_HMEDITORPICKENGINE_EVENT_SETPICKENDPOS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORPICKENGINE_EVENT_SETPICKENDPOS ) {
		assert( FALSE );
		return;
	}
	PosObjBase* pPosPickEnd = (PosObjBase*)pEventParam;
	unsigned int uCLIndex;
	unsigned int uXPosInCanvas;
	POINT ptViewLTOriginInCanvasCur;
	POINT ptViewLTOriginInCanvasNew;
	unsigned int uCLTopPos;
	unsigned int uCLHeight;
	unsigned int uStuffObjHeight;
	unsigned int uStuffObjYTopPos;
	CanvasLineInfo* pCLInfo = NULL;
	RECT rcViewInWnd;
	RECT rcViewInCanvas;
	unsigned int uViewHeight;

	if ( !pPosPickEnd ) 
		return;
	if ( !pPosPickEnd->GetPosition( uCLIndex, uXPosInCanvas, uStuffObjHeight, m_pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	ptViewLTOriginInCanvasCur = m_pEditorRoot->m_pEditorView->GetCanvas()->GetViewLTOriginInCanvas();
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	m_pEditorRoot->m_pEditorView->GetCanvas()->RectWnd2Canvas( rcViewInWnd, rcViewInCanvas );
	if ( ( rcViewInWnd.left > rcViewInWnd.right ) || ( rcViewInWnd.top > rcViewInWnd.bottom ) )
		return;
	uViewHeight = rcViewInWnd.bottom - rcViewInWnd.top;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->GetLineTopPositon( uCLIndex, uCLTopPos ) ) {
		assert( FALSE );
		return;
	}
	pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
	if ( !pCLInfo ) 
		return;
	uCLHeight = pCLInfo->m_uHeight;
	//
	uStuffObjYTopPos = uCLTopPos + uCLHeight - uStuffObjHeight;
	if ( ( uStuffObjYTopPos >= rcViewInCanvas.top ) && ( uStuffObjYTopPos + uStuffObjHeight <= rcViewInCanvas.bottom ) )
		return;
	
	// calculate ptViewLTOriginInCanvasNew.
	if ( !_CalcNewViewLTOriginInCanvas( uCLTopPos, uCLHeight, ptViewLTOriginInCanvasNew ) )
		return;
	if ( 0 == memcmp( &ptViewLTOriginInCanvasCur, &ptViewLTOriginInCanvasNew, sizeof( POINT ) ) )
		return; // no change so skip it.
		
	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->SetViewLTOriginInCanvas( ptViewLTOriginInCanvasNew );
}

void HMEditorViewOriginEngine::_On_HMEDITORCANVAS_EVENT_CANVASSIZE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORCANVAS_EVENT_CANVASSIZE ) {
		assert( FALSE );
		return;
	}
	POINT ptViewLTOriginInCanvasCur;
	POINT ptViewLTOriginInCanvasNew;
	RECT rcViewInWnd;
	unsigned int uViewHeight;
	unsigned int uCurAllStuffObjTotalHeight;

	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	uViewHeight = rcViewInWnd.bottom - rcViewInWnd.top;
	ptViewLTOriginInCanvasCur = m_pEditorRoot->m_pEditorView->GetCanvas()->GetViewLTOriginInCanvas();
	uCurAllStuffObjTotalHeight = m_pEditorRoot->m_pEditorLayoutEngine->GetCurAllStuffObjTotalHeight();

	if ( uCurAllStuffObjTotalHeight > uViewHeight ) {
		// calculate ptViewLTOriginInCanvasNew
		ptViewLTOriginInCanvasNew.x = ptViewLTOriginInCanvasCur.x;
		ptViewLTOriginInCanvasNew.y = min( ptViewLTOriginInCanvasCur.y, ( uCurAllStuffObjTotalHeight - uViewHeight ) );
		// adjust view top-left origin position in canvas.
		m_pEditorRoot->m_pEditorView->GetCanvas()->SetViewLTOriginInCanvas( ptViewLTOriginInCanvasNew );
	} else {
		// adjust view top-left origin position in canvas.
		ptViewLTOriginInCanvasNew.x = ptViewLTOriginInCanvasCur.x;
		ptViewLTOriginInCanvasNew.y = 0;
		m_pEditorRoot->m_pEditorView->GetCanvas()->SetViewLTOriginInCanvas( ptViewLTOriginInCanvasNew );
	}
	
}

void HMEditorViewOriginEngine::_On_HMEDITORCARETENGINE_EVENT_UPDATECARETPOS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORCARETENGINE_EVENT_UPDATECARETPOS ) {
		assert( FALSE );
		return;
	}
	CaretObjBase* pCaretObjCur = NULL;
	POINT ptCaretInCanvas;
	unsigned int uCaretHeight;
	POINT ptViewLTOriginInCanvasCur;
	POINT ptViewLTOriginInCanvasNew;
	unsigned int uStuffObjIdCaretHit;
	
	pCaretObjCur = ( CaretObjBase* )pEventParam;
	if ( !pCaretObjCur )
		return;
		
	if ( pCaretObjCur->GetHitStuffObjId( uStuffObjIdCaretHit ) ) {
		if ( !m_pEditorRoot->m_pEditorLayoutEngine->IsStuffObjHere( uStuffObjIdCaretHit ) )
			return;
	}

	if ( !pCaretObjCur->CalcPosition( ptCaretInCanvas, uCaretHeight ) ) {
		assert( FALSE );
		return;
	}
	ptViewLTOriginInCanvasCur = m_pEditorRoot->m_pEditorView->GetCanvas()->GetViewLTOriginInCanvas();
	//
	if ( !_CalcNewViewLTOriginInCanvas( ptCaretInCanvas.y, uCaretHeight, ptViewLTOriginInCanvasNew ) ) {
		return;
	}
	if ( 0 == memcmp( &ptViewLTOriginInCanvasCur, &ptViewLTOriginInCanvasNew, sizeof( POINT ) ) )
		return;
	// set new view left-top origin position in canvas.
	if ( !m_pEditorRoot->m_pEditorView->GetCanvas()->SetViewLTOriginInCanvas( ptViewLTOriginInCanvasNew ) ) {
		assert( FALSE );
	}

	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
}

BOOL HMEditorViewOriginEngine::_CalcNewViewLTOriginInCanvas( unsigned int uYPosStartNeedShow, unsigned int uHeightNeedShow, POINT& ptViewLTOriginInCanvasNew ) {
	if ( m_uFlag & HMEVOEFLAG_NEUTRALGEAR )
		return FALSE;
	RECT rcViewInWnd;
	RECT rcViewInCanvas;
	unsigned int uViewHeight;
	
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( ( rcViewInWnd.left > rcViewInWnd.right ) 
	  || ( rcViewInWnd.top > rcViewInWnd.bottom ) ) 
	  return FALSE;
	if ( !m_pEditorRoot->m_pEditorView->GetCanvas()->RectWnd2Canvas( rcViewInWnd, rcViewInCanvas ) ) {
		assert( FALSE );
		return FALSE;
	}
	uViewHeight = rcViewInCanvas.bottom - rcViewInCanvas.top;
	// calculate ptViewLTOriginInCanvasNew
	if ( uYPosStartNeedShow < rcViewInCanvas.top ) {
		if ( uViewHeight > uHeightNeedShow ) {
			ptViewLTOriginInCanvasNew.x = rcViewInCanvas.left;
			ptViewLTOriginInCanvasNew.y = uYPosStartNeedShow;
		} else {
			ptViewLTOriginInCanvasNew.x = rcViewInCanvas.left;
			ptViewLTOriginInCanvasNew.y = ( uYPosStartNeedShow + uHeightNeedShow ) - uViewHeight;
		}
	} else {
		if ( ( uYPosStartNeedShow + uHeightNeedShow ) <= rcViewInCanvas.bottom ) {
			ptViewLTOriginInCanvasNew.x = rcViewInCanvas.left;
			ptViewLTOriginInCanvasNew.y = rcViewInCanvas.top;
		} else {
			ptViewLTOriginInCanvasNew.x = rcViewInCanvas.left;
			ptViewLTOriginInCanvasNew.y = ( uYPosStartNeedShow + uHeightNeedShow ) - uViewHeight;
		}
	}
	
	return TRUE;
}
