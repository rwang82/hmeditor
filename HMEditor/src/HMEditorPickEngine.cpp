#include "stdafx.h"
#include "HMEditorPickEngine.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorMisc.h"
#include "StuffObjTxtSeg.h"
#include "PositionObj.h"
#include "PickEngineStateInit.h"
#include "PickEngineStatePickSuccess.h"
#include "PickEngineStateMoveStuffObj.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include <assert.h>
//
PickEngineStateBase::PickEngineStateBase( HMEditorPickEngine* pEditorPickEngine )
: m_pEditorPickEngine( pEditorPickEngine ) {

}
//
PickEngineStateBase::~PickEngineStateBase() {}
//
#define HMEPEFLAG_NONE (0x00000000)
#define HMEPEFLAG_MOUSEPICK_ENABLE (0x00000001)
#define HMEPEFLAG_ENTER_DRAGDROPMODE (0x00000002)
//
HMEditorPickEngine::HMEditorPickEngine( HMEditorRoot* pEditorRoot )
: m_ePickState( EPICKSTATE_INIT )
, m_pEditorRoot( pEditorRoot )
, m_pPosObjPickStart( NULL ) 
, m_pPosObjPickEnd( NULL )
, m_ptLBtnDownMoveBegin( NULL )
, m_uFlag( HMEPEFLAG_NONE )
, m_uPickEndXPosOrigin( 0 ) {
	_Init();
}

HMEditorPickEngine::~HMEditorPickEngine() {
	_UnInit();
}

void HMEditorPickEngine::_Init() {
	//
	assert( m_mapState2Engine.size() == 0 );
	if ( m_mapState2Engine.size() != 0 )
		return;
	m_mapState2Engine[ EPICKSTATE_INIT ] = new CPickEngineStateInit( this );
	m_mapState2Engine[ EPICKSTATE_PICK_SUCCESS ] = new CPickEngineStatePickSuccess( this );
	m_mapState2Engine[ EPICKSTATE_MOVE_STUFFOBJ ] = new CPickEngineStateMoveStuffObj( this );
	//

}

void HMEditorPickEngine::_UnInit() {
	//
	if ( m_ptLBtnDownMoveBegin )
		delete m_ptLBtnDownMoveBegin;
	m_ptLBtnDownMoveBegin = NULL;
	//
	if ( m_pPosObjPickStart )
		delete m_pPosObjPickStart;
	m_pPosObjPickStart = NULL;
	if ( m_pPosObjPickEnd ) 
		delete m_pPosObjPickEnd;
	m_pPosObjPickEnd = NULL;
	//
	//
	state2pickengine_map_type::iterator itState2Engine, iendState2Engine;
	PickEngineStateBase* pPickEngine = NULL;

	iendState2Engine = m_mapState2Engine.end();
	for ( itState2Engine = m_mapState2Engine.begin(); itState2Engine!=iendState2Engine; ++itState2Engine ) {
		pPickEngine = (itState2Engine)->second;
		delete pPickEngine;
		pPickEngine = NULL;
	}
	m_mapState2Engine.clear();
}

void HMEditorPickEngine::_SetPickState( ENUMPICKSTATETYPE ePickState ) { 
	// maybe need one more State specify when m_pPosObjPickStart == NULL.
	ENUMPICKSTATETYPE oldState;

	oldState = m_ePickState;
	// switch state.
	if ( ePickState != m_ePickState ) {
		m_mapState2Engine[ ePickState ]->ReSet();
		m_mapState2Engine[ m_ePickState ]->ReSet();
	}
	m_ePickState = ePickState; 
	
	// notify
	Notify( HMEDITORPICKENGINE_EVENT_STATE_CHANGED, (long)oldState, (long)m_ePickState );

	// do some check operation.
	// check m_pPosObjPickEnd
	if ( m_ePickState == EPICKSTATE_PICK_SUCCESS ) {
		assert( m_pPosObjPickEnd );
	} else if ( m_ePickState == EPICKSTATE_INIT ) {
		if ( m_pPosObjPickEnd )
			delete m_pPosObjPickEnd;
		m_pPosObjPickEnd = NULL;
	}
	// check m_ptLBtnDownMoveBegin.
	if ( m_ePickState == EPICKSTATE_MOVE_STUFFOBJ ) {
		assert( m_ptLBtnDownMoveBegin );
	} else {
		if ( m_ptLBtnDownMoveBegin )
			delete m_ptLBtnDownMoveBegin;
		m_ptLBtnDownMoveBegin = NULL;
	}
}

void HMEditorPickEngine::_ClearLBtnDownMoveBeginPoint() {
	if ( m_ptLBtnDownMoveBegin )
		delete m_ptLBtnDownMoveBegin;
	m_ptLBtnDownMoveBegin = NULL;
}

void HMEditorPickEngine::_SetLBtnDownMoveBeginPoint( const POINT& ptMoveBegin ) {
	assert( !m_ptLBtnDownMoveBegin );
	if ( !m_ptLBtnDownMoveBegin ) {
		m_ptLBtnDownMoveBegin = new POINT();
	}
	//
	m_ptLBtnDownMoveBegin->x = ptMoveBegin.x;
	m_ptLBtnDownMoveBegin->y = ptMoveBegin.y;
}

PickEngineStateBase* HMEditorPickEngine::_GetEngineInner() {
	if ( m_mapState2Engine.find( m_ePickState ) == m_mapState2Engine.end() ) {
		assert( FALSE );
		return NULL;
	}
	return m_mapState2Engine[ m_ePickState ];
}

BOOL HMEditorPickEngine::_IsMousePickEnable() {
	return m_uFlag & HMEPEFLAG_MOUSEPICK_ENABLE;
}

void HMEditorPickEngine::_EnableMousePick( BOOL bEnable ) {
	if ( bEnable ) {
		m_uFlag |= HMEPEFLAG_MOUSEPICK_ENABLE;
	} else {
		m_uFlag &= ~HMEPEFLAG_MOUSEPICK_ENABLE;
	}
}

BOOL HMEditorPickEngine::IsPointInPickDestrict( const POINT& ptHitTestInCanvas ) {
	return _IsPointInPickDestrict( ptHitTestInCanvas );
}

void HMEditorPickEngine::PickAll() {
	PosObjBase* pPosPickStart = NULL;
	PosObjBase* pPosPickEnd = NULL;
	const CanvasLineInfo* pCLInfoEnd = NULL;
	unsigned int uStuffObjCountInEndLine = 0;
	unsigned int uStuffObjIdEnd;
	unsigned int uStuffObjIndexEnd;
	unsigned int uXPosPickEndOrigin;

	// get uStuffObjIdEnd.
	pCLInfoEnd = m_pEditorRoot->m_pEditorLayoutEngine->GetEndLineInfo();
	if ( !pCLInfoEnd ) {
		assert( FALSE );
		return;
	}
	uStuffObjCountInEndLine = pCLInfoEnd->m_containerStuffObjId.size();
	if ( uStuffObjCountInEndLine == 0 )
		return;
	uStuffObjIdEnd = pCLInfoEnd->m_containerStuffObjId[ uStuffObjCountInEndLine - 1 ];
	// get uStuffObjIndexEnd.
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( uStuffObjIdEnd, uStuffObjIndexEnd ) ) {
		assert( FALSE );
		return;
	}

	//
	pPosPickStart = new CPosObjBegin();
	pPosPickEnd = new CPosObjStone( uStuffObjIndexEnd, CPosObjStone::ESIDETYPE_RIGHT );
	uXPosPickEndOrigin = pCLInfoEnd->m_uEndPosition;
	_SetPickStartPosObj( pPosPickStart );
	_SetPickEndPosObj( pPosPickEnd, &uXPosPickEndOrigin );

	//
	_CheckPickEngineState();
}

void HMEditorPickEngine::Update( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORWNDMSGSINK_EVENT_MSG:
		{
			_On_HMEDITORWNDMSGSINK_EVENT_MSG( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING:
		{
			_On_HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORCARETENGINE_EVENT_CARETOBJ_MOVE:
		{
			_On_HMEDITORCARETENGINE_EVENT_CARETOBJ_MOVE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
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
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJ:
		{
			_On_HMEDITORDATA_EVENT_INSERT_STUFFOBJ( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJS:
		{
#ifdef _DEBUG
			DWORD dwTickBegin;
			DWORD dwTickEnd;
			TCHAR szMsg[200];

			dwTickBegin = ::GetTickCount();
#endif //_DEBUG
			_On_HMEDITORDATA_EVENT_INSERT_STUFFOBJS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
#ifdef _DEBUG
			dwTickEnd = ::GetTickCount();
			_stprintf_s( szMsg, _T("HMEDITORDATA_EVENT_INSERT_STUFFOBJS in HMEditorPickEngine time:%dms\n"), dwTickEnd - dwTickBegin );
			::OutputDebugString( szMsg );
#endif //_DEBUG
		}
		break;
	default:
		break;
	}
}

void HMEditorPickEngine::_On_HMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_ERASING_STUFFOBJ ) {
		assert( FALSE );
		return;
	}

	if ( m_ePickState != EPICKSTATE_INIT )
		CancelPick();
}

void HMEditorPickEngine::_On_HMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_ERASING_STUFFOBJS ) {
		assert( FALSE );
		return;
	}

	if ( m_ePickState != EPICKSTATE_INIT )
		CancelPick();
}

void HMEditorPickEngine::_On_HMEDITORDATA_EVENT_INSERT_STUFFOBJ( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_INSERT_STUFFOBJ ) {
		assert( FALSE );
		return;
	}

	if ( m_ePickState != EPICKSTATE_INIT )
		CancelPick();
}

void HMEditorPickEngine::_On_HMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_INSERT_STUFFOBJS ) {
		assert( FALSE );
		return;
	}

	if ( m_ePickState != EPICKSTATE_INIT )
		CancelPick();
}

void HMEditorPickEngine::_SetPickStartPosObj( PosObjBase* pPosObj ) {
	if ( m_pPosObjPickStart == pPosObj ) return;
	//
	if ( m_pPosObjPickStart )
		delete m_pPosObjPickStart;
	m_pPosObjPickStart = pPosObj;
}

void HMEditorPickEngine::_SetPickEndPosObj( PosObjBase* pPosObj, const unsigned int* puXPosInCanvasOrigin ) {
	if ( !pPosObj ) {
		if ( puXPosInCanvasOrigin ) {
			assert( FALSE );
			return;
		}
	}
	
	// save m_uPickEndXPosOrigin
	if ( puXPosInCanvasOrigin ) {
		m_uPickEndXPosOrigin = *puXPosInCanvasOrigin;
	}
	//
	if ( m_pPosObjPickEnd == pPosObj ) 
		return;
	//
	if ( m_pPosObjPickEnd )
		delete m_pPosObjPickEnd;
	m_pPosObjPickEnd = pPosObj;
	
	//
	Notify( HMEDITORPICKENGINE_EVENT_SETPICKENDPOS, (long)(m_pPosObjPickEnd), 0 );
}

void HMEditorPickEngine::_On_HMEDITORCARETENGINE_EVENT_CARETOBJ_MOVE( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	CaretObjBase* pCurCaretObj = NULL;

	pCurCaretObj = m_pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
	if ( pCurCaretObj ) {
		PosObjBase* pPosPickStart = NULL;

		pPosPickStart = pCurCaretObj->CreatePosObj();
		_SetPickStartPosObj( pPosPickStart );
		_SetPickEndPosObj( NULL );
	}
}

void HMEditorPickEngine::_On_HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	CaretObjBase* pCaretObjOld = (CaretObjBase*)pEventParam;
	CaretObjBase* pCaretObjNew = (CaretObjBase*)pEventParam2;
	
	if ( pCaretObjNew ) {
		PosObjBase* pPosPickStart = NULL;

		pPosPickStart = pCaretObjNew->CreatePosObj();
		_SetPickStartPosObj( pPosPickStart );
		_SetPickEndPosObj( NULL );
	}
	
}

void HMEditorPickEngine::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	HMEditorWndMsg* pWndMsg = (HMEditorWndMsg*)pEventParam;
	if ( !pWndMsg ) return;
	PickEngineStateBase* pPickEngineInner = NULL;

	pPickEngineInner = _GetEngineInner();
	if ( !pPickEngineInner ) {
		assert( FALSE );
		return;
	}

	pPickEngineInner->On_HMEDITORWNDMSGSINK_EVENT_MSG( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
}

BOOL HMEditorPickEngine::_IsPointInPickDestrict( const POINT& ptHitTestInCanvas ) {
	if ( !m_pPosObjPickStart || !m_pPosObjPickEnd )
		return FALSE;
	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	const CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCanvasLineIndex;
	unsigned int uCLIndexForward;
	unsigned int uXPosForward;
	unsigned int uStuffObjHeightForward;
	unsigned int uCLIndexBackward;
	unsigned int uXPosBackward;
	unsigned int uStuffObjHeightBackward;
	
	if ( !_GetPickRange( &pPosObjForward, &pPosObjBackward ) ) {
		assert( FALSE );
		return FALSE;
	}
	// get pCLInfo & uCanvasLineIndex 
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( ptHitTestInCanvas.y, &pCLInfo, &uCanvasLineIndex ) ) 
		return FALSE;
	if ( !pCLInfo ) {
		assert( FALSE );
		return FALSE;
	}
	// get uCLIndexForward and uXPosForward.
	if ( !pPosObjForward->GetPosition( uCLIndexForward, uXPosForward, uStuffObjHeightForward, m_pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	// get uCLIndexBackward and uXPosBackward.
	if ( !pPosObjBackward->GetPosition( uCLIndexBackward, uXPosBackward, uStuffObjHeightBackward, m_pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	// do check operation.
	if ( ( uCanvasLineIndex < uCLIndexForward ) || ( uCanvasLineIndex > uCLIndexBackward ) ) {
		return FALSE;
	} else if ( uCanvasLineIndex == uCLIndexForward ) {
		if ( uCanvasLineIndex == uCLIndexBackward ) {
			return ( ptHitTestInCanvas.x >= uXPosForward ) && ( ptHitTestInCanvas.x <= uXPosBackward );
		} 
		return ptHitTestInCanvas.x >= uXPosForward;
	} else if ( uCanvasLineIndex == uCLIndexBackward ) {
		if ( uCanvasLineIndex == uCLIndexForward ) {
			return ( ptHitTestInCanvas.x >= uXPosForward ) && ( ptHitTestInCanvas.x <= uXPosBackward );
		}
		return ptHitTestInCanvas.x <= uXPosBackward;
	} else if ( ( uCanvasLineIndex > uCLIndexForward ) && ( uCanvasLineIndex < uCLIndexBackward ) ) {
		return TRUE;
	} else {
		assert( FALSE );
		return FALSE;
	}
	
	assert( FALSE );
	return FALSE;
}

BOOL HMEditorPickEngine::IsInMousePickMode() {
	return m_uFlag & HMEPEFLAG_MOUSEPICK_ENABLE;
}

void HMEditorPickEngine::CancelPick() {
	_SetPickStartPosObj( NULL );
	_SetPickEndPosObj( NULL );
	_CheckPickEngineState();
}

BOOL HMEditorPickEngine::SetPickRange( const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward ) {
	if ( !pPosObjForward || !pPosObjBackward ) {
		assert( FALSE );
		return FALSE;
	}
	if ( pPosObjBackward->IsLessEqual( pPosObjForward, m_pEditorRoot ) ) 
		return FALSE;
	
	_SetPickStartPosObj( pPosObjForward->Clone() );
	_SetPickEndPosObj( pPosObjBackward->Clone() );
	_CheckPickEngineState();
	return TRUE;
}

BOOL HMEditorPickEngine::GetPickRange( const PosObjBase** ppPosObjForward, const PosObjBase** ppPosObjBackward ) {
	if ( !m_pPosObjPickStart || !m_pPosObjPickEnd )
		return FALSE;
	return _GetPickRange( ppPosObjForward, ppPosObjBackward );
}

BOOL HMEditorPickEngine::_GetPickRange( const PosObjBase** ppPosObjForward, const PosObjBase** ppPosObjBackward ) {
	if ( !m_pPosObjPickStart || !m_pPosObjPickEnd ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !ppPosObjForward || !ppPosObjBackward ) {
		assert( FALSE );
		return FALSE;
	}
	
	if ( m_pPosObjPickStart->IsLessEqual( m_pPosObjPickEnd, m_pEditorRoot ) ) {
		*ppPosObjForward = m_pPosObjPickStart;
		*ppPosObjBackward = m_pPosObjPickEnd;
	} else {
		*ppPosObjForward = m_pPosObjPickEnd;
		*ppPosObjBackward = m_pPosObjPickStart;
	}
	
	return TRUE;
}

void HMEditorPickEngine::_CheckPickEngineState() {
	if ( m_pPosObjPickStart && m_pPosObjPickEnd 
		&& ( !m_pPosObjPickStart->IsEqual( m_pPosObjPickEnd, m_pEditorRoot ) ) ) {
			if ( m_ptLBtnDownMoveBegin ) {
				_SetPickState( EPICKSTATE_MOVE_STUFFOBJ );
			} else {
			_SetPickState( EPICKSTATE_PICK_SUCCESS );
		}
	} else {
		_SetPickState( EPICKSTATE_INIT );
	}

	_DrawStuffObjState();
}

void HMEditorPickEngine::_UnionStuffObjIdContainer( const stuffobjid_container_type& containerSrc1, const stuffobjid_container_type& containerSrc2, stuffobjid_container_type& containerDest ) {
	containerDest.clear();
	stuffobjid_container_type::const_iterator citStuffObjIdSrc2, ciendStuffObjIdSrc2;
	stuffobjid_container_type::iterator itIdDest, iendIdDest;
	
	containerDest = containerSrc1;
	ciendStuffObjIdSrc2 = containerSrc2.end();
	for ( citStuffObjIdSrc2 = containerSrc2.begin(); citStuffObjIdSrc2<ciendStuffObjIdSrc2; ++citStuffObjIdSrc2 ) {
		iendIdDest = containerDest.end();
		for ( itIdDest = containerDest.begin(); itIdDest!=iendIdDest; ++itIdDest ) {
			if ( *citStuffObjIdSrc2 == *itIdDest )
				break;
		}
		if ( itIdDest != iendIdDest )
			continue;
		//
		containerDest.push_back( *citStuffObjIdSrc2 );
	}
}

void HMEditorPickEngine::_FilterStuffObjId( const stuffobjid_container_type& containerStuffObjIdSelOld, const stuffobjid_container_type& containerStuffObjIdSelCur, stuffobjid_container_type& containerStuffObjIdResumeToNormal ) {
	stuffobjid_container_type::const_iterator citStuffObjIdOld, ciendStuffObjIdOld;
	stuffobjid_container_type::const_iterator citStuffObjIdCur, ciendStuffObjIdCur;

	ciendStuffObjIdOld = containerStuffObjIdSelOld.end();
	for ( citStuffObjIdOld = containerStuffObjIdSelOld.begin(); citStuffObjIdOld!=ciendStuffObjIdOld; ++citStuffObjIdOld ) {
		ciendStuffObjIdCur = containerStuffObjIdSelCur.end();
		for ( citStuffObjIdCur = containerStuffObjIdSelCur.begin(); citStuffObjIdCur!=ciendStuffObjIdCur; ++citStuffObjIdCur ) {
			if ( *citStuffObjIdOld == *citStuffObjIdCur ) {
				break;
			}
		}
		if ( citStuffObjIdCur != ciendStuffObjIdCur )
			continue;
		//
		containerStuffObjIdResumeToNormal.push_back( *citStuffObjIdOld );
	}
}

void HMEditorPickEngine::_DrawStuffObjState() {
	switch ( m_ePickState )
	{
	case EPICKSTATE_INIT:
		{
			HMEditorData::stuffobj_container_type containerStuffObj;
			HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
			StuffObjBase* pStuffObj = NULL;
		
			if ( m_pPosObjPickEnd ) {
				_SetPickEndPosObj( NULL );
			}
			if ( m_containerStuffObjIdSel.size() == 0 ) {
				m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
				return;
			}
			// get containerStuffObj.
			if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( m_containerStuffObjIdSel, containerStuffObj ) ) {
				assert( FALSE ); 
				m_containerStuffObjIdSel.clear();
				return;
			}
			// let the stuff objects resume to it's normal state, which have been picked before.
			iendStuffObj = containerStuffObj.end();
			for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
				pStuffObj = ( *itStuffObj );
				pStuffObj->_ClearPickDistrict();
				pStuffObj->Show( m_pEditorRoot, m_pEditorRoot->m_pEditorView->GetCanvas(), FALSE );
			}	
			m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
			//
			m_containerStuffObjIdSel.clear();
		}
		break;
	case EPICKSTATE_MOVE_STUFFOBJ:
		{
			::OutputDebugString(_T("Enter _DrawStuffObjState EPICKSTATE_MOVE_STUFFOBJ...\n"));
		}
	case EPICKSTATE_PICK_SUCCESS:
		{
			assert( m_pPosObjPickStart && m_pPosObjPickEnd );
			HMEditorData::stuffobj_container_type containerStuffObj;
			HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
			StuffObjBase* pStuffObj = NULL;
			stuffobjid_container_type containerStuffObjIdCur;
			stuffobjid_container_type containerStuffObjIdResumeToNormal;
			stuffobjid_container_type containerStuffObjIdPickStateChange;
			stuffobjid_container_type containerStuffObjIdUnion;
			const PosObjBase* pPosObjForward = NULL;
			const PosObjBase* pPosObjBackward = NULL;
			BOOL bStateChanged = FALSE;

			if ( !_GetPickRange( &pPosObjForward, &pPosObjBackward ) ) {
				assert( FALSE );
				return;
			}
			if ( !pPosObjForward || !pPosObjBackward ) {
				assert( FALSE );
				return;
			}
			//
			containerStuffObjIdCur.clear();
			_FetchStuffObjId( pPosObjForward, pPosObjBackward, containerStuffObjIdCur );
			// find out containerStuffObjIdResumeToNormal.
			_FilterStuffObjId( m_containerStuffObjIdSel, containerStuffObjIdCur, containerStuffObjIdResumeToNormal );
			// clear pick district flag.
			if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( containerStuffObjIdResumeToNormal, containerStuffObj ) ) {
				assert( FALSE );
				return;
			}
			iendStuffObj = containerStuffObj.end();
			for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
				pStuffObj = (*itStuffObj);
				pStuffObj->_ClearPickDistrict();
			}
			// mark pick district flag.
			if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( containerStuffObjIdCur, containerStuffObj ) ) {
				assert( FALSE );
				return;
			}
			// mark pick district and get containerStuffObjIdPickStateChange.
			containerStuffObjIdPickStateChange.clear();
			iendStuffObj = containerStuffObj.end();
			for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
				pStuffObj = (*itStuffObj);
				bStateChanged = TRUE;
				pStuffObj->_MarkPickDistrict( m_pEditorRoot, pPosObjForward, pPosObjBackward, bStateChanged );
				if ( bStateChanged )
					containerStuffObjIdPickStateChange.push_back( pStuffObj->GetId() );
			}

			// get containerStuffObjIdUnion
			_UnionStuffObjIdContainer( containerStuffObjIdResumeToNormal, containerStuffObjIdPickStateChange, containerStuffObjIdUnion );
			// draw containerStuffObjIdUnion
			if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( containerStuffObjIdUnion, containerStuffObj ) ) {
				assert( FALSE );
				return;
			}
			iendStuffObj = containerStuffObj.end();
			for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
				pStuffObj = (*itStuffObj);
				pStuffObj->Show( m_pEditorRoot, m_pEditorRoot->m_pEditorView->GetCanvas(), FALSE );
			}
			m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
			// update m_containerStuffObjIdSel 
			m_containerStuffObjIdSel = containerStuffObjIdCur;
		}
		break;
	default:
		break;
	}
}

BOOL HMEditorPickEngine::_CreatePosObj( unsigned int uCanvasLineIndex, unsigned int uXPosInCanvas, PosObjBase** ppPosObjHit ) {
	if ( !ppPosObjHit ) return FALSE;
	PosObjBase* pNewPosObj = NULL;
	StuffObjBase* pStuffObjHit = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	CanvasLineInfo* pCLInfo = NULL;
	const StuffSegmentLocationInfo* pSSLInfo = NULL;
	unsigned int uStuffObjIndex = 0;

	//
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uCanvasLineIndex, uXPosInCanvas, &pStuffObjHit ) ) {
		unsigned int uSizeStuffObjCL;
		unsigned int uStuffObjIdCLEnd;
		
		pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCanvasLineIndex );
		if ( !pCLInfo ) {
			assert( FALSE );
			return FALSE;
		}
		uSizeStuffObjCL = pCLInfo->m_containerStuffObjId.size();
		if ( uSizeStuffObjCL == 0 ) {
			assert( uCanvasLineIndex == 0 );
			//
			pNewPosObj = new CPosObjBegin();
			*ppPosObjHit = pNewPosObj;
			return TRUE;
		} else {
			uStuffObjIdCLEnd = pCLInfo->m_containerStuffObjId[ uSizeStuffObjCL - 1 ];

			if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjIdCLEnd, &pStuffObjHit ) ) {
				assert( FALSE );
				return FALSE;
			}
		}
	}
	if ( !pStuffObjHit ) {
		assert( FALSE );
		return FALSE;
	}
	//
	pNewPosObj = pStuffObjHit->CreatePosObj( uCanvasLineIndex, uXPosInCanvas, m_pEditorRoot );
	if ( !pNewPosObj ) {
		pSSLInfo = pStuffObjHit->GetSSLInfoByCLIndex( uCanvasLineIndex );
		if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( pStuffObjHit->GetId(), uStuffObjIndex ) ) {
			assert( FALSE );
			return FALSE;
		}
		if ( uXPosInCanvas > pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace/2 )
			pNewPosObj = new CPosObjStone( uStuffObjIndex, CPosObjStone::ESIDETYPE_RIGHT );
		else
			pNewPosObj = new CPosObjStone( uStuffObjIndex, CPosObjStone::ESIDETYPE_LEFT );
	}
	assert( pNewPosObj );
	*ppPosObjHit = pNewPosObj;
	return TRUE;
}

BOOL HMEditorPickEngine::_FetchStuffObjId( const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, stuffobjid_container_type& containerStuffObjIdSel ) {
	if ( !pPosObjForward || !pPosObjBackward ) return FALSE;
	unsigned int uStuffObjIndexBegin;
	unsigned int uStuffObjIndexEnd;

	if ( !pPosObjForward->GetPickStartStuffObjIndex( uStuffObjIndexBegin, m_pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !pPosObjBackward->GetPickEndStuffObjIndex( uStuffObjIndexEnd, m_pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	if ( uStuffObjIndexEnd < uStuffObjIndexBegin ) {
		//assert( FALSE ); it's OK. 
		return FALSE;
	}
	
	return m_pEditorRoot->m_pEditorData->GetStuffObjId( uStuffObjIndexBegin, uStuffObjIndexEnd, containerStuffObjIdSel );
}

BOOL HMEditorPickEngine::_MakeSurePickStartEndPos() {
	// make sure pick start position.
	if ( !m_pPosObjPickStart ) {	
		CaretObjBase* pCaretObjCur = NULL;
		PosObjBase* pPickStartNew = NULL;

		pCaretObjCur = m_pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
		if ( !pCaretObjCur )
			return FALSE;

		{
			unsigned int uStuffObjId;
			TCHAR szMsg[100];

			pCaretObjCur->GetHitStuffObjId( uStuffObjId );
			_stprintf_s( szMsg, _T("Caret HitTest uStuffObjId:%d\n"), uStuffObjId );
			::OutputDebugString( szMsg );
		}

		pPickStartNew = pCaretObjCur->CreatePosObj();
		_SetPickStartPosObj( pPickStartNew );
	}
	//
	if ( !m_pPosObjPickStart ) {
		assert( FALSE );
		return FALSE;
	}
	// make sure pick end position.
	if ( !m_pPosObjPickEnd ) {
		unsigned int uXPosPickEndOrigin;
		unsigned int uCLIndexTmp;
		unsigned int uStuffObjHeight;

		if ( !m_pPosObjPickStart->GetPosition( uCLIndexTmp, uXPosPickEndOrigin, uStuffObjHeight, m_pEditorRoot ) ) {
			assert( FALSE );
			return FALSE;
		}
		_SetPickEndPosObj( m_pPosObjPickStart->Clone(), &uXPosPickEndOrigin );
	}
	
	assert( m_pPosObjPickStart && m_pPosObjPickEnd );
	return ( m_pPosObjPickStart && m_pPosObjPickEnd );
}

void HMEditorPickEngine::_MovePickEndPos_Left() {
	if ( !_MakeSurePickStartEndPos() )
		return;
	if ( !m_pPosObjPickEnd ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkCheckState( this, &HMEditorPickEngine::_CheckPickEngineState );
	unsigned int uStuffObjIndexCur;
	StuffObjBase* pStuffObjLeftSide = NULL;
	PosObjBase* pPickEndNew = NULL;
	unsigned int uXPosPickEndOrigin = 0;
	unsigned int uCLIndexTmp;
	unsigned int uStuffObjHeight;
	unsigned int uSSLCount;
	unsigned int uStuffObjHeightPickEndOrigin;
	StuffSegmentLocationInfo* pSSLInfo = NULL;

	//
	if ( m_pPosObjPickEnd->MoveStep( PosObjBase::EDIRECTION_LEFT, m_pEditorRoot ) ) {
		// update m_uPickEndXPosOrigin
		if ( !m_pPosObjPickEnd->GetPosition( uCLIndexTmp, uXPosPickEndOrigin, uStuffObjHeight, m_pEditorRoot ) ) {
			assert( FALSE );
			return;
		}
		m_uPickEndXPosOrigin = uXPosPickEndOrigin;
		//
		Notify( HMEDITORPICKENGINE_EVENT_PICKENDPOS_MOVE, (long)m_pPosObjPickEnd, 0 );
		return;
	}
	// get pStuffObjLeftSide
	if ( !m_pPosObjPickEnd->HitTest( uStuffObjIndexCur, m_pEditorRoot ) ) {
		return;
	}
 	if ( uStuffObjIndexCur == 0 )
		return; // at the beginning. so skip turn left operation.
	pStuffObjLeftSide = m_pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndexCur - 1 );
	//
	uSSLCount = pStuffObjLeftSide->GetSSLInfoCount();
	if ( uSSLCount == 0 ) {
		assert( FALSE );
		return;
	}
	pSSLInfo = pStuffObjLeftSide->GetSSLInfo( uSSLCount - 1 );
	//
	pPickEndNew = pStuffObjLeftSide->CreatePosObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, m_pEditorRoot );
	if ( !pPickEndNew ) {
		pPickEndNew = new CPosObjStone( uStuffObjIndexCur - 1, CPosObjStone::ESIDETYPE_RIGHT );
	}
	//
	pPickEndNew->MoveStep( PosObjBase::EDIRECTION_LEFT, m_pEditorRoot );
	// set new pick end pos
	if ( pPickEndNew->GetPosition( uCLIndexTmp, uXPosPickEndOrigin, uStuffObjHeightPickEndOrigin, m_pEditorRoot ) ) {
		_SetPickEndPosObj( pPickEndNew, &uXPosPickEndOrigin );
	} else {
		assert( FALSE );
		_SetPickEndPosObj( pPickEndNew, NULL );
	}
}

void HMEditorPickEngine::_MovePickEndPos_Right() {
	if ( !_MakeSurePickStartEndPos() )
		return;
	if ( !m_pPosObjPickEnd ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkCheckState( this, &HMEditorPickEngine::_CheckPickEngineState );
	unsigned int uCLIndexTmp;
	unsigned int uXPosPickEndOrigin;
	unsigned int uStuffObjIndexHitTest;
	unsigned int uStuffObjCount;
	unsigned int uStuffObjHeightPickEngOrigin;
	unsigned int uStuffObjHeightTmp;
	StuffObjBase* pStuffObjNext = NULL;
	unsigned int uSSLCount = 0;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	PosObjBase* pPickEndNew = NULL;

	//
	if ( m_pPosObjPickEnd->MoveStep( PosObjBase::EDIRECTION_RIGHT, m_pEditorRoot ) ) {
		// update m_uPickEndXPosOrigin
		if ( !m_pPosObjPickEnd->GetPosition( uCLIndexTmp, uXPosPickEndOrigin, uStuffObjHeightPickEngOrigin, m_pEditorRoot ) ) {
			assert( FALSE );
			return;
		}
		m_uPickEndXPosOrigin  = uXPosPickEndOrigin;
		//
		Notify( HMEDITORPICKENGINE_EVENT_PICKENDPOS_MOVE, (long)m_pPosObjPickEnd, 0 );
		return;
	}
	//
	uStuffObjCount = m_pEditorRoot->m_pEditorData->GetStuffObjCount();
	if ( uStuffObjCount == 0 )
		return;
	//
	if ( !m_pPosObjPickEnd->HitTest( uStuffObjIndexHitTest, m_pEditorRoot ) ) {
		assert( uStuffObjCount == 0 );
		return;
	}
	if ( uStuffObjCount == uStuffObjIndexHitTest )
		return;
	//
	pStuffObjNext = m_pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndexHitTest + 1 );
	if ( !pStuffObjNext ) {
		assert( uStuffObjIndexHitTest + 1 == uStuffObjCount );
		return;
	}
	//
	uSSLCount = pStuffObjNext->GetSSLInfoCount();
	if ( uSSLCount == 0 ) {
		assert( FALSE );
		return;
	}
	pSSLInfo = pStuffObjNext->GetSSLInfo( 0 );
	//
	pPickEndNew = pStuffObjNext->CreatePosObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart, m_pEditorRoot );
	if ( !pPickEndNew ) {
		pPickEndNew = new CPosObjStone( uStuffObjIndexHitTest + 1, CPosObjStone::ESIDETYPE_LEFT );
	}

	//
	pPickEndNew->MoveStep( PosObjBase::EDIRECTION_RIGHT, m_pEditorRoot );

	// set new pick end position.
	if ( pPickEndNew->GetPosition( uCLIndexTmp, uXPosPickEndOrigin, uStuffObjHeightTmp, m_pEditorRoot ) ) {
		_SetPickEndPosObj( pPickEndNew, &uXPosPickEndOrigin );
	} else {
		assert( FALSE );
		_SetPickEndPosObj( pPickEndNew, NULL );
	}
}

void HMEditorPickEngine::_MovePickEndPos_Up() {
	if ( !_MakeSurePickStartEndPos() )
		return;
	if ( !m_pPosObjPickEnd ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkCheckState( this, &HMEditorPickEngine::_CheckPickEngineState );
	unsigned int uCLIndexPickEnd;
	unsigned int uXPosPickEnd;
	unsigned int uSutffObjHeightPickEnd;
	unsigned int uCLCount;
	PosObjBase* pPosObjNew = NULL;

	uCLCount = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	if ( !m_pPosObjPickEnd->GetPosition( uCLIndexPickEnd, uXPosPickEnd, uSutffObjHeightPickEnd, m_pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	if ( uCLIndexPickEnd == 0 ) {
		m_uPickEndXPosOrigin = 0;
		if ( !_CreatePosObj( 0, m_uPickEndXPosOrigin, &pPosObjNew ) ) {
			assert( FALSE );
			return;
		}
	} else {
		//{
		//	TCHAR szMsg[100];
		//	_stprintf_s( szMsg, _T("in _MovePickEndPos_Up, m_uPickEndXPosOrigin:%d\n"), m_uPickEndXPosOrigin );
		//	::OutputDebugString( szMsg );
		//}
		if ( !_CreatePosObj( uCLIndexPickEnd - 1, m_uPickEndXPosOrigin, &pPosObjNew ) ) {
			assert( FALSE );
			return;
		}
	}
	if ( !pPosObjNew ) {
		assert( FALSE );
		return;
	}

	//
	_SetPickEndPosObj( pPosObjNew );
}

void HMEditorPickEngine::_MovePickEndPos_Down() {
	if ( !_MakeSurePickStartEndPos() )
		return;
	if ( !m_pPosObjPickEnd ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkCheckState( this, &HMEditorPickEngine::_CheckPickEngineState );
	unsigned int uCLIndexPickEnd;
	unsigned int uXPosPickEnd;
	unsigned int uStuffObjHeightPickEnd;
	unsigned int uCLCount;
	PosObjBase* pPosObjNew = NULL;
	CanvasLineInfo* pCLInfo = NULL;

	uCLCount = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	if ( uCLCount == 0 ) {
		assert( FALSE );
		return;
	}
	if ( !m_pPosObjPickEnd->GetPosition( uCLIndexPickEnd, uXPosPickEnd, uStuffObjHeightPickEnd, m_pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	if ( uCLIndexPickEnd + 1 >= uCLCount ) {
		pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLCount - 1 );
		if ( !pCLInfo ) {
			assert( FALSE );
			return;
		}
		m_uPickEndXPosOrigin = pCLInfo->m_uEndPosition;
		if ( !_CreatePosObj( uCLCount - 1, m_uPickEndXPosOrigin, &pPosObjNew ) )  {
			assert( FALSE );
			return;
		}
	} else {
		if ( !_CreatePosObj( uCLIndexPickEnd + 1, m_uPickEndXPosOrigin, &pPosObjNew ) ) {
			assert( FALSE );
			return;
		}
	}
	if ( !pPosObjNew ) {
		assert( FALSE );
		return;
	}
	//
	_SetPickEndPosObj( pPosObjNew );
}

void HMEditorPickEngine::_MovePickEndPos_Home() {
	if ( !_MakeSurePickStartEndPos() )
		return;
	if ( !m_pPosObjPickEnd ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkCheckState( this, &HMEditorPickEngine::_CheckPickEngineState );
	unsigned int uCLIndexPickEnd;
	unsigned int uXPosPickEnd;
	unsigned int uStuffObjPickEnd;
	PosObjBase* pPosObjNew = NULL;
	unsigned int uXPosInCanvasOrigin;

	if ( !m_pPosObjPickEnd->GetPosition( uCLIndexPickEnd, uXPosPickEnd, uStuffObjPickEnd, m_pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	if ( !_CreatePosObj( uCLIndexPickEnd, 0, &pPosObjNew ) ) {
		assert( FALSE );
		return;
	}
	if ( !pPosObjNew ) {
		assert( FALSE );
		return;
	}
	//
	uXPosInCanvasOrigin = 0;
	_SetPickEndPosObj( pPosObjNew, &uXPosInCanvasOrigin );
	
}

void HMEditorPickEngine::_MovePickEndPos_End() {
	if ( !_MakeSurePickStartEndPos() )
		return;
	if ( !m_pPosObjPickEnd ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkCheckState( this, &HMEditorPickEngine::_CheckPickEngineState );
	unsigned int uCLIndexPickEnd;
	unsigned int uXPosPickEnd;
	unsigned int uStuffObjHeightPickEnd;
	PosObjBase* pPosObjNew = NULL;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uXPosInCanvasOrigin;

	if ( !m_pPosObjPickEnd->GetPosition( uCLIndexPickEnd, uXPosPickEnd, uStuffObjHeightPickEnd, m_pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndexPickEnd );
	if ( !pCLInfo ) {
		assert( FALSE );
		return;
	}
	if ( !_CreatePosObj( uCLIndexPickEnd, pCLInfo->m_uEndPosition, &pPosObjNew ) ) {
		assert( FALSE );
		return;
	}
	if ( !pPosObjNew ) {
		assert( FALSE );
		return;
	}
	//
	uXPosInCanvasOrigin = pCLInfo->m_uEndPosition;
	_SetPickEndPosObj( pPosObjNew, &uXPosInCanvasOrigin );
}

void HMEditorPickEngine::_EnterDragDropMode() {
	m_uFlag |= HMEPEFLAG_ENTER_DRAGDROPMODE;
}

void HMEditorPickEngine::_ExitDragDropMode() {
	m_uFlag &= ~HMEPEFLAG_ENTER_DRAGDROPMODE;
}

BOOL HMEditorPickEngine::IsInDragDropMode() {
	return m_uFlag & HMEPEFLAG_ENTER_DRAGDROPMODE;
}





