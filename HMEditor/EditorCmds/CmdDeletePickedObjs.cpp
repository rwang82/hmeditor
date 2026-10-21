#include "stdafx.h"
#include "CmdDeletePickedObjs.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorPickEngine.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "CaretObjBegin.h"
#include "CaretObjStone.h"
#include "CaretObjTxtSeg.h"
#include "StuffObjTxtSeg.h"
#include "PositionObj.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include <assert.h>
//
#define CMDDELPICKOBJS_FLAG_NONE (0x00000000)
#define CMDDELPICKOBJS_FLAG_OWN_SNAPSHOT (0x00000001)
//
static BOOL IsSameStuffObjIdContainer( const HMEditorPickEngine::stuffobjid_container_type& containerLHV, const HMEditorPickEngine::stuffobjid_container_type& containerRHV );
static BOOL IsSameStuffObjContainer( const HMEditorData::stuffobj_container_type& containerLHV, const HMEditorData::stuffobj_container_type& containerRHV );
//
CCmdDeletePickedObjs::CCmdDeletePickedObjs( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot )
, m_bExecute( FALSE )
, m_pPosPickStart( NULL )
, m_pPosPickEnd( NULL )
, m_uStuffObjIndexPicked1st( 0 )
, m_pStuffObjUnPickForwardPart( NULL )
, m_pStuffObjUnPickBackwardPart( NULL )
, m_uFlag( CMDDELPICKOBJS_FLAG_NONE ) {

}

CCmdDeletePickedObjs::~CCmdDeletePickedObjs() {
	//
	if ( m_pPosPickStart )
		delete m_pPosPickStart;
	m_pPosPickStart = NULL;
	//
	if ( m_pPosPickEnd )
		delete m_pPosPickEnd;
	m_pPosPickEnd = NULL;
	//
	if ( m_bExecute ) {
		_ClearAllStuffObjPicked();
	} else {
		if ( m_pStuffObjUnPickForwardPart )
			delete m_pStuffObjUnPickForwardPart;
		m_pStuffObjUnPickForwardPart = NULL;
		if ( m_pStuffObjUnPickBackwardPart )
			delete m_pStuffObjUnPickBackwardPart;
		m_pStuffObjUnPickBackwardPart = NULL;
		//
		if ( m_pPosPickStart )
			delete m_pPosPickStart;
		m_pPosPickStart = NULL;
		if ( m_pPosPickEnd )
			delete m_pPosPickEnd;
		m_pPosPickEnd = NULL;
	}
}

BOOL CCmdDeletePickedObjs::_TakeSnapshot() {
	if ( m_uFlag & CMDDELPICKOBJS_FLAG_OWN_SNAPSHOT )
		return TRUE;
	const PosObjBase* pPosPickForward = NULL;
	const PosObjBase* pPosPickBackward = NULL;
	StuffObjBase* pStuffObjForward = NULL;
	StuffObjBase* pStuffObjBackward = NULL;
	unsigned int uStuffObjIdPicked1st;
	StuffObjBase* pStuffObj = NULL;
	//unsigned int uPosForwardStuffObjIndex;
	//unsigned int uPosBackwardStuffObjIndex;
	stuffobjid_container_type containerStuffObjIdPicked;
	HMEditorPickEngine::ENUMPICKSTATETYPE ePickState;

	ePickState = m_pEditorRoot->m_pEditorPickEngine->GetPickState();
	if ( ( ePickState != HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS )
		&& ( ePickState != HMEditorPickEngine::EPICKSTATE_MOVE_STUFFOBJ )) {
			return FALSE;
	}
	// save m_pPosPickStart and m_pPosPickEnd.
	if ( m_pPosPickStart ) {
		delete m_pPosPickStart;
		m_pPosPickStart = NULL;
	}
	m_pPosPickStart = m_pEditorRoot->m_pEditorPickEngine->m_pPosObjPickStart->Clone();
	CFuncPack fpkDelPosPickStart( gfnDelAnyObj< PosObjBase >, m_pPosPickStart );
	//
	if ( m_pPosPickEnd ) {
		delete m_pPosPickEnd;
		m_pPosPickEnd = NULL;
	}
	m_pPosPickEnd = m_pEditorRoot->m_pEditorPickEngine->m_pPosObjPickEnd->Clone();
	CFuncPack fpkDelPosPickEnd( gfnDelAnyObj< PosObjBase >, m_pPosPickEnd );

	// get containerStuffObjIdPicked.
	if ( !m_pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosPickForward, &pPosPickBackward ) ) {
		assert( FALSE );
		return FALSE;
	}
	containerStuffObjIdPicked.clear();
	if ( !m_pEditorRoot->m_pEditorPickEngine->_FetchStuffObjId( pPosPickForward, pPosPickBackward, containerStuffObjIdPicked ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !IsSameStuffObjIdContainer( containerStuffObjIdPicked, m_pEditorRoot->m_pEditorPickEngine->m_containerStuffObjIdSel ) ) {
		assert( FALSE );
		return FALSE;
	}
	//
	if ( containerStuffObjIdPicked.size() == 0 ) {
		assert( FALSE );
		return FALSE;
	}
	// save to m_containerStuffObjPicked
	if ( m_containerStuffObjPicked.size() != 0 ) {
		assert( FALSE );
		m_containerStuffObjPicked.clear();
	}
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( containerStuffObjIdPicked, m_containerStuffObjPicked ) ) {
		assert( FALSE );
		return FALSE;
	}
	// save to m_uStuffObjIndexPicked1st 
	uStuffObjIdPicked1st = containerStuffObjIdPicked[ 0 ];
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( uStuffObjIdPicked1st, m_uStuffObjIndexPicked1st ) ) {
		assert( FALSE );
		return FALSE;
	}
	// create the forward no picked part of 1st stuff object picked.
	//pPosPickForward->CreateForwardNoPickPart( m_pEditorRoot, &m_pStuffObjUnPickForwardPart );
	pStuffObjForward = m_containerStuffObjPicked[ 0 ];
	pStuffObjForward->CloneForwardHalfPart( pPosPickForward, m_pEditorRoot, &m_pStuffObjUnPickForwardPart );
	CFuncPack fpkDelStuffObjUnPickForwardPart( gfnDelAnyObj< StuffObjBase >, m_pStuffObjUnPickForwardPart );
	if ( !m_pStuffObjUnPickForwardPart ) {
		fpkDelStuffObjUnPickForwardPart.Cancel();
	}
	
	// create the backward no picked part of last stuff object picked.
	//pPosPickBackward->CreateBackwardNoPickPart( m_pEditorRoot, &m_pStuffObjUnPickBackwardPart );
	pStuffObjBackward = m_containerStuffObjPicked[ m_containerStuffObjPicked.size() - 1 ];
	pStuffObjBackward->CloneBackwardHalfPart( pPosPickBackward, m_pEditorRoot, &m_pStuffObjUnPickBackwardPart );
	CFuncPack fpkDelStuffObjUnPickBackwardPart( gfnDelAnyObj< StuffObjBase >, m_pStuffObjUnPickBackwardPart );
	if ( !m_pStuffObjUnPickBackwardPart ) {
		fpkDelStuffObjUnPickBackwardPart.Cancel();
	}
	
	//
	fpkDelStuffObjUnPickBackwardPart.Cancel();
	fpkDelStuffObjUnPickForwardPart.Cancel();
	fpkDelPosPickStart.Cancel();
	fpkDelPosPickEnd.Cancel();
	m_uFlag |= CMDDELPICKOBJS_FLAG_OWN_SNAPSHOT;
	return TRUE;
}

void CCmdDeletePickedObjs::_GetStuffObjIdNeedErase( stuffobjid_container_type& containerStuffObjIdPicked ) const {
	if ( containerStuffObjIdPicked.size() != 0 ) {
		assert( FALSE );
		containerStuffObjIdPicked.clear();
	}
	stuffobj_container_type::const_iterator citStuffObj, ciendStuffObj;

	ciendStuffObj = m_containerStuffObjPicked.end();
	for ( citStuffObj = m_containerStuffObjPicked.begin(); citStuffObj!=ciendStuffObj; ++citStuffObj ) {
		containerStuffObjIdPicked.push_back( (*citStuffObj)->GetId() );
	}
}

BOOL CCmdDeletePickedObjs::Execute() {
	if ( !m_pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	if ( m_bExecute ) return TRUE;
	stuffobj_container_type containerStuffObjErased;
	stuffobjid_container_type containerStuffObjIdPicked;

	// take snapshot for rollback operation.
	if ( !_TakeSnapshot() ) {
		FALSE;
	}
	//
	m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkExitNeutralGear( m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->AddStopUpdate2ViewRefCount();
	CMemFuncPack mfpkReleaseStopUpdate2ViewRefCount( m_pEditorRoot->m_pEditorView->GetCanvas(), &HMEditorCanvas::ReleaseStopUpdate2ViewRefCount );

	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();

	// erase all stuff object picked. save to m_containerStuffObjPicked.
	_GetStuffObjIdNeedErase( containerStuffObjIdPicked );
	containerStuffObjErased.clear();
	if ( !m_pEditorRoot->m_pEditorData->EraseStuffObjs( containerStuffObjIdPicked, containerStuffObjErased ) ) {
		assert( FALSE );
		return FALSE;
	}
	assert( IsSameStuffObjContainer( m_containerStuffObjPicked, containerStuffObjErased ) );

	// insert m_pStuffObjUnPickBackwardPart
	if ( m_pStuffObjUnPickBackwardPart ) {
		m_pEditorRoot->m_pEditorData->InsertStuffObj( m_uStuffObjIndexPicked1st, m_pStuffObjUnPickBackwardPart );
	}

	// insert m_pStuffObjUnPickForwardPart
	if ( m_pStuffObjUnPickForwardPart ) {
		m_pEditorRoot->m_pEditorData->InsertStuffObj( m_uStuffObjIndexPicked1st, m_pStuffObjUnPickForwardPart );
	}
	
	//
	mfpkReleaseStopUpdate2ViewRefCount.Do();
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();

	//
	mfpkExitNeutralGear.Do();
	_SetCaretAfterExecute();
	
	m_bExecute = TRUE;
	return TRUE;
}

void CCmdDeletePickedObjs::_ClearAllStuffObjPicked() {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj = NULL;
	
	iendStuffObj = m_containerStuffObjPicked.end();
	for ( itStuffObj = m_containerStuffObjPicked.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = (*itStuffObj);
		if ( pStuffObj )
			delete pStuffObj;
		pStuffObj = NULL;
	}
	m_containerStuffObjPicked.clear();
}

BOOL CCmdDeletePickedObjs::Rollback() {
	if ( !m_pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !m_bExecute ) return TRUE;
	StuffObjBase* pStuffObjTmp = NULL;

	//
	m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkExitNeutralGear( m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->AddStopUpdate2ViewRefCount();
	CMemFuncPack mfpkReleaseStopUpdate2ViewRefCount( m_pEditorRoot->m_pEditorView->GetCanvas(), &HMEditorCanvas::ReleaseStopUpdate2ViewRefCount );
	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();

	// erase m_pStuffObjUnPickForwardPart if need.
	if ( m_pStuffObjUnPickForwardPart ) {
		m_pEditorRoot->m_pEditorData->EraseStuffObj( m_uStuffObjIndexPicked1st, &pStuffObjTmp );
		if ( m_pStuffObjUnPickForwardPart->GetId() != pStuffObjTmp->GetId() ) {
			assert( FALSE );
			return FALSE;
		}
	}
	// erase m_pStuffObjUnPickBackwardPart if need.
	if ( m_pStuffObjUnPickBackwardPart ) {
		m_pEditorRoot->m_pEditorData->EraseStuffObj( m_uStuffObjIndexPicked1st, &pStuffObjTmp );
		if ( m_pStuffObjUnPickBackwardPart->GetId() != pStuffObjTmp->GetId() ) {
			assert( FALSE );
			return FALSE;
		}
	}
	
	mfpkExitNeutralGear.Do();

	// insert all stuff object in m_containerStuffObjPicked picked.
	if ( !m_pEditorRoot->m_pEditorData->InsertStuffObjs( m_uStuffObjIndexPicked1st, m_containerStuffObjPicked ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	// set pick range in HMEditorPickEngine .
	m_pEditorRoot->m_pEditorPickEngine->_SetPickStartPosObj( m_pPosPickStart->Clone() );
	m_pEditorRoot->m_pEditorPickEngine->_SetPickEndPosObj( m_pPosPickEnd->Clone() );
	m_pEditorRoot->m_pEditorPickEngine->_ClearLBtnDownMoveBeginPoint();
	m_pEditorRoot->m_pEditorPickEngine->_CheckPickEngineState();
	assert( m_pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS );
	
	//
	mfpkReleaseStopUpdate2ViewRefCount.Do();
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
	
	//
	m_bExecute = FALSE;
	return TRUE;
}

BOOL IsSameStuffObjContainer( const HMEditorData::stuffobj_container_type& containerLHV, const HMEditorData::stuffobj_container_type& containerRHV ) {
	if ( containerLHV.size() != containerRHV.size() )
		return FALSE;
	unsigned int uCount;

	uCount = containerLHV.size();
	for ( unsigned int uIndex = 0; uIndex < uCount; ++uIndex ) {
		if ( containerLHV[ uIndex ]->GetId() != containerRHV[ uIndex ]->GetId() )
			return FALSE;
	}

	return TRUE;
}

BOOL IsSameStuffObjIdContainer( const HMEditorPickEngine::stuffobjid_container_type& containerLHV, const HMEditorPickEngine::stuffobjid_container_type& containerRHV ) {
	if ( containerLHV.size() != containerRHV.size() )
		return FALSE;
	unsigned int uCount;
	
	uCount = containerLHV.size();
	for ( unsigned int uIndex = 0; uIndex < uCount; ++uIndex ) {
		if ( containerLHV[ uIndex ] != containerRHV[ uIndex ] )
			return FALSE;
	}
	
	return TRUE;
}

BOOL CCmdDeletePickedObjs::_SetCaretAfterExecute() {
	CaretObjBase* pCaretObjNew = NULL;
	unsigned int uSSLInfoCount;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	unsigned int uStuffObjCount; 
	StuffObjBase* pStuffObj = NULL;
	
	if ( m_pStuffObjUnPickForwardPart ) {
		uSSLInfoCount = m_pStuffObjUnPickForwardPart->GetSSLInfoCount();
		if ( uSSLInfoCount == 0 ) {
			assert( FALSE );
			return FALSE;
		}
		pSSLInfo = m_pStuffObjUnPickForwardPart->GetSSLInfo( uSSLInfoCount - 1 );
		if ( !pSSLInfo ) {
			assert( FALSE );
			return FALSE;
		}
		pCaretObjNew = m_pStuffObjUnPickForwardPart->CreateCaretObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, this->m_pEditorRoot );
	} else if ( m_pStuffObjUnPickBackwardPart ) {
		uSSLInfoCount = m_pStuffObjUnPickBackwardPart->GetSSLInfoCount();
		if ( uSSLInfoCount == 0 ) {
			assert( FALSE );
			return FALSE;
		}
		pSSLInfo = m_pStuffObjUnPickBackwardPart->GetSSLInfo( 0 );
		if ( !pSSLInfo ) {
			assert( FALSE );
			return FALSE;
		}
		pCaretObjNew = m_pStuffObjUnPickBackwardPart->CreateCaretObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart, this->m_pEditorRoot );
	} else {
		uStuffObjCount = m_pEditorRoot->m_pEditorData->GetStuffObjCount();
		if ( m_uStuffObjIndexPicked1st == 0 ) {
			if ( uStuffObjCount == 0 ) {
				pCaretObjNew = new CaretObjBegin( m_pEditorRoot, 0 );
			} else {
				pStuffObj = m_pEditorRoot->m_pEditorData->GetStuffObj( 0 );
				if ( !pStuffObj ) {
					assert( FALSE );
					return FALSE;
				}
				pCaretObjNew = pStuffObj->CreateCaretObj( 0, 0, m_pEditorRoot );
				if ( !pCaretObjNew ) {
					pCaretObjNew = new CaretObjStone( m_pEditorRoot, 0, pStuffObj->GetId(), CaretObjStone::ESIDETYPE_FORWARD );
				}
				assert( pCaretObjNew );
			}
		} else {
			pStuffObj = m_pEditorRoot->m_pEditorData->GetStuffObj( m_uStuffObjIndexPicked1st - 1 );
			if ( !pStuffObj ) {
				assert( FALSE );
				return FALSE;
			}
			uSSLInfoCount = pStuffObj->GetSSLInfoCount();
			if ( uSSLInfoCount == 0 ) {
				assert( FALSE );
				return FALSE;
			}
			pSSLInfo = pStuffObj->GetSSLInfo( uSSLInfoCount - 1 );
			pCaretObjNew = pStuffObj->CreateCaretObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, m_pEditorRoot );
			if ( !pCaretObjNew ) {
				pCaretObjNew = new CaretObjStone( m_pEditorRoot, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, pStuffObj->GetId(), CaretObjStone::ESIDETYPE_BACKWORD );
			}
			assert( pCaretObjNew );
		}
	}

	if ( !pCaretObjNew ) {
		assert( FALSE );
		return FALSE;
	}
	//
	m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pCaretObjNew );
	return TRUE;
}
