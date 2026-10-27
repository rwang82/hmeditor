#include "stdafx.h"
#include "CmdSetAttribute.h"
#include "PositionObj.h"
#include "HMEditorData.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorPickEngine.h"
#include "StuffObjAttributeBase.h"
#include "funcpack.h"
#include "memfuncpack.h"
#include "CaretObjStone.h"
#include <assert.h>
//
#define CMDSETATTRI_FLAG_NONE (0x00000000)
#define CMDSETATTRI_FLAG_EXECUTE (0x00000001)
#define CMDSETATTRI_FLAG_OWN_SNAPSHOT (0x00000002)
#define CMDSETATTRI_FLAG_SETPICKSTATE (0x00000004)
//
CCmdSetAttribute::CCmdSetAttribute( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, const stuffobjattri_container_type& containerAttri, BOOL bSetPickState )
: m_pEditorRoot( pEditorRoot ) 
, m_pPosObjForward( NULL )
, m_pPosObjBackward( NULL )
, m_pPosObjPickForward( NULL )
, m_pPosObjPickBackward( NULL )
, m_uFlag( bSetPickState ? CMDSETATTRI_FLAG_SETPICKSTATE : CMDSETATTRI_FLAG_NONE )
, m_pStuffObjForwardHalfPartClone( NULL )
, m_pStuffObjBackHalfPartClone( NULL )
, m_uStuffObjInsert( 0 ) {
	stuffobjattri_container_type::const_iterator citAttri, ciendAttri;

	if ( !m_pEditorRoot || !pPosObjBegin || !pPosObjEnd )
		return;
	//
	if ( pPosObjBegin->IsLessEqual( pPosObjEnd, pEditorRoot ) ) {
		m_pPosObjForward = pPosObjBegin->Clone();
		m_pPosObjBackward = pPosObjEnd->Clone();
	} else {
		m_pPosObjForward = pPosObjEnd->Clone();
		m_pPosObjBackward = pPosObjBegin->Clone();
	}
	//
	ciendAttri = containerAttri.end();
	for ( citAttri = containerAttri.begin(); citAttri != ciendAttri; ++citAttri ) {
		m_containerAttri.push_back( (*citAttri)->Clone() );
	}
}

CCmdSetAttribute::~CCmdSetAttribute() {
	stuffobjattri_container_type::iterator itAttri, iendAttri;
	StuffObjAttributeBase* pStuffObjAttribute = NULL;
	
	//
	if ( m_uFlag & CMDSETATTRI_FLAG_EXECUTE ) {
		_ClearStuffObjOrigin();
	} else {
		_ClearStuffObjClone();
		// rolled back: the half-part clones were erased from the document
		// for redo and are held by these members alone - free them (in the
		// execute state they are live in the document and freed with it)
		if ( m_pStuffObjForwardHalfPartClone ) {
			delete m_pStuffObjForwardHalfPartClone;
			m_pStuffObjForwardHalfPartClone = NULL;
		}
		if ( m_pStuffObjBackHalfPartClone ) {
			delete m_pStuffObjBackHalfPartClone;
			m_pStuffObjBackHalfPartClone = NULL;
		}
	}

	//
	if ( m_pPosObjPickForward ) {
		delete m_pPosObjPickForward;
		m_pPosObjPickForward = NULL;
	}
	if ( m_pPosObjPickBackward ) {
		delete m_pPosObjPickBackward;
		m_pPosObjPickBackward = NULL;
	}

	//
	iendAttri = m_containerAttri.end();
	for ( itAttri = m_containerAttri.begin(); itAttri!=iendAttri; ++itAttri ) {
		pStuffObjAttribute = (*itAttri);
		delete pStuffObjAttribute;
		pStuffObjAttribute = NULL;
	}
	m_containerAttri.clear();
	//
	if ( m_pPosObjForward )
		delete m_pPosObjForward;
	m_pPosObjForward = NULL;
	//
	if ( m_pPosObjBackward )
		delete m_pPosObjBackward;
	m_pPosObjBackward = NULL;
}

void CCmdSetAttribute::_ClearStuffObjOrigin() {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj = NULL;

	iendStuffObj = m_containerStuffObjOriginal.end();
	for ( itStuffObj = m_containerStuffObjOriginal.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = *itStuffObj;
		delete pStuffObj;
		pStuffObj = NULL;
	}	
	m_containerStuffObjOriginal.clear();
}

void CCmdSetAttribute::_ClearStuffObjClone() {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObjTmp = NULL;

	iendStuffObj = m_containerStuffObjClone.end();
	for ( itStuffObj = m_containerStuffObjClone.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObjTmp = *itStuffObj;
		delete pStuffObjTmp;
		pStuffObjTmp = NULL;
	}
	m_containerStuffObjClone.clear();
}

BOOL CCmdSetAttribute::_TakeSnapshot() {
	if ( m_uFlag & CMDSETATTRI_FLAG_OWN_SNAPSHOT )
		return TRUE;
	if ( ( m_containerStuffObjOriginal.size() != 0 ) || m_pStuffObjForwardHalfPartClone || m_pStuffObjBackHalfPartClone ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uStuffObjIndexForwardHit;
	unsigned int uStuffObjIndexBackwardHit;
	StuffObjBase* pStuffObjPick1st = NULL;
	StuffObjBase* pStuffObjPickLastOne = NULL;
	const PosObjBase* pPosObjPickForward = NULL;
	const PosObjBase* pPosObjPickBackward = NULL;

	//
	m_pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosObjPickForward, &pPosObjPickBackward );
	if ( pPosObjPickForward && pPosObjPickBackward ) {
		m_pPosObjPickForward = pPosObjPickForward->Clone();
		m_pPosObjPickBackward = pPosObjPickBackward->Clone();
	}
	//
	if ( !m_pPosObjForward->HitTest( uStuffObjIndexForwardHit, m_pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	// save m_uStuffObjInsert
	m_uStuffObjInsert = uStuffObjIndexForwardHit;
	if ( !m_pPosObjBackward->HitTest( uStuffObjIndexBackwardHit, m_pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( uStuffObjIndexForwardHit > uStuffObjIndexBackwardHit ) {
		assert( FALSE );
		return FALSE;
	}

	// get m_containerStuffObjOriginal
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjs( uStuffObjIndexForwardHit, ( uStuffObjIndexBackwardHit - uStuffObjIndexForwardHit + 1 ), m_containerStuffObjOriginal ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( m_containerStuffObjOriginal.size() == 0 ) {
		return FALSE;
	}

	// get m_pStuffObjForwardHalfPartClone and m_pStuffObjBackHalfPartClone
	pStuffObjPick1st = m_containerStuffObjOriginal[ 0 ];
	pStuffObjPickLastOne = m_containerStuffObjOriginal[ m_containerStuffObjOriginal.size() - 1 ];
	pStuffObjPick1st->CloneForwardHalfPart( m_pPosObjForward, m_pEditorRoot, &m_pStuffObjForwardHalfPartClone );
	pStuffObjPickLastOne->CloneBackwardHalfPart( m_pPosObjBackward, m_pEditorRoot, &m_pStuffObjBackHalfPartClone );

	// get m_containerStuffObjClone
	assert( m_containerStuffObjClone.size() == 0 );
	_GetStuffObjsNeedSetAttri( m_containerStuffObjClone );

	// set attribute.
	_SetAttribute( m_containerStuffObjClone, m_containerAttri );

	m_uFlag |= CMDSETATTRI_FLAG_OWN_SNAPSHOT;
	return TRUE;
}

BOOL CCmdSetAttribute::Execute() {
	if ( m_uFlag & CMDSETATTRI_FLAG_EXECUTE ) 
		return TRUE;
	
	//
	if ( !_TakeSnapshot() )
		return FALSE;
	
	//
	m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkCaretEngineExitNeutralGear( m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->AddStopUpdate2ViewRefCount();
	CMemFuncPack mfpkReleaseStopUpdate2ViewRefCount( m_pEditorRoot->m_pEditorView->GetCanvas(), &HMEditorCanvas::ReleaseStopUpdate2ViewRefCount );
	
	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();
	
	// erase original stuff objects.
	_EraseOriginStuffObj();
	
	//
	_InsertBackwardHalfPart();
	
	//
	_InsertStuffObjsNewAttri();
	
	//
	_InsertForwardHalfPart();
	
	//
	if ( m_uFlag & CMDSETATTRI_FLAG_SETPICKSTATE )
		_SetPickStateForStuffObjNewAttri();

	//
	mfpkReleaseStopUpdate2ViewRefCount.Do();
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();

	//
	mfpkCaretEngineExitNeutralGear.Do();

	if ( !( m_uFlag & CMDSETATTRI_FLAG_SETPICKSTATE ) )
		_SetCaretToTailOfStuffObjsNewAttri();

	m_uFlag |= CMDSETATTRI_FLAG_EXECUTE;
	return TRUE;
}

void CCmdSetAttribute::_SetCaretToTailOfStuffObjsNewAttri() {
	if ( m_containerStuffObjClone.size() == 0 )
		return;
	CaretObjBase* pCaretObjNew = NULL;
	StuffObjBase* pStuffObjLastOne = NULL;
	unsigned int uCLIndex;
	unsigned int uXPosInCanvas;

	pStuffObjLastOne = m_containerStuffObjClone[ m_containerStuffObjClone.size() - 1 ];
	if ( !pStuffObjLastOne->GetEndPos( uCLIndex, uXPosInCanvas ) ) {
		assert( FALSE );
		return;
	}
	//
	m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( uCLIndex, uXPosInCanvas );
}

void CCmdSetAttribute::_InsertStuffObjsNewAttri() {
	if ( m_containerStuffObjClone.size() == 0 )
		return;
	m_pEditorRoot->m_pEditorData->InsertStuffObjs( m_uStuffObjInsert, m_containerStuffObjClone );
}

void CCmdSetAttribute::_InsertForwardHalfPart() {
	if ( !m_pStuffObjForwardHalfPartClone )
		return;
	m_pEditorRoot->m_pEditorData->InsertStuffObj( m_uStuffObjInsert, m_pStuffObjForwardHalfPartClone );
}

void CCmdSetAttribute::_InsertBackwardHalfPart() {
	if ( !m_pStuffObjBackHalfPartClone )
		return;
	m_pEditorRoot->m_pEditorData->InsertStuffObj( m_uStuffObjInsert, m_pStuffObjBackHalfPartClone );
}

void CCmdSetAttribute::_GetStuffObjsId( const stuffobj_container_type& containerStuffObj, stuffobjid_container_type& containerStuffObjId ) {
	stuffobj_container_type::const_iterator citStuffObj, ciendStuffObj;

	containerStuffObjId.clear();
	ciendStuffObj = containerStuffObj.end();
	for ( citStuffObj = containerStuffObj.begin(); citStuffObj!=ciendStuffObj; ++citStuffObj ) {
		containerStuffObjId.push_back( (*citStuffObj)->GetId() );
	}
}

void CCmdSetAttribute::_EraseOriginStuffObj() {
	stuffobjid_container_type containerStuffObjId;
	stuffobj_container_type containerStuffObjTmp;
	
	_GetStuffObjsId( m_containerStuffObjOriginal, containerStuffObjId );
	//
	m_pEditorRoot->m_pEditorData->EraseStuffObjs( containerStuffObjId, containerStuffObjTmp );
	assert( m_containerStuffObjOriginal.size() == containerStuffObjTmp.size() );
}

void CCmdSetAttribute::_GetStuffObjsNeedSetAttri( stuffobj_container_type& containerStuffObj ) {
	if ( !m_pPosObjForward || !m_pPosObjBackward ) {
		assert( FALSE );
		return;
	}
	stuffobj_container_type::const_iterator itStuffObjOrigin, iendStuffObjOrigin;
	StuffObjBase* pStuffObjCloneInRange = NULL;
	
	iendStuffObjOrigin = m_containerStuffObjOriginal.end();
	for ( itStuffObjOrigin = m_containerStuffObjOriginal.begin(); itStuffObjOrigin != iendStuffObjOrigin; ++itStuffObjOrigin ) {
		pStuffObjCloneInRange = NULL;
		if( (*itStuffObjOrigin)->CloneInRange( m_pPosObjForward, m_pPosObjBackward, m_pEditorRoot, &pStuffObjCloneInRange ) ) {
			if ( !pStuffObjCloneInRange ) {
				assert( FALSE );
				continue;
			}
			containerStuffObj.push_back( pStuffObjCloneInRange );
		}
	}
}

void CCmdSetAttribute::_SetAttribute( stuffobj_container_type& containerStuffObj, const stuffobjattri_container_type& containerAttri ) {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;

	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		(*itStuffObj)->SetAttributes( containerAttri, m_pEditorRoot );
	}
}

BOOL CCmdSetAttribute::Rollback() {
	if ( !(m_uFlag & CMDSETATTRI_FLAG_EXECUTE) ) 
		return TRUE;

	//
	m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkCaretEngineExitNeutralGear( m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->AddStopUpdate2ViewRefCount();
	CMemFuncPack mfpkReleaseStopUpdate2ViewRefCount( m_pEditorRoot->m_pEditorView->GetCanvas(), &HMEditorCanvas::ReleaseStopUpdate2ViewRefCount );
	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();

	//
	_EraseForwardHalfPart();
	//
	_EraseStuffObjsNewAttri();
	//
	_EraseBackwardHalfPart();
	//
	_InsertOriginStuffObj();
	//
	_SetPickStateForStuffObjOrigin();

	//
	mfpkReleaseStopUpdate2ViewRefCount.Do();
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
	//
	mfpkCaretEngineExitNeutralGear.Do();

	m_uFlag &= ~CMDSETATTRI_FLAG_EXECUTE;
	return TRUE;
}

void CCmdSetAttribute::_InsertOriginStuffObj() {
	if ( m_containerStuffObjOriginal.size() == 0 )
		return;
	m_pEditorRoot->m_pEditorData->InsertStuffObjs( m_uStuffObjInsert, m_containerStuffObjOriginal );
}

void CCmdSetAttribute::_EraseForwardHalfPart() {
	if ( !m_pStuffObjForwardHalfPartClone )
		return;
	StuffObjBase* pStuffObjTmp = NULL;

	if ( !m_pEditorRoot->m_pEditorData->EraseStuffObj( m_uStuffObjInsert, &pStuffObjTmp ) ) {
		assert( FALSE );
		return;
	}
	assert( m_pStuffObjForwardHalfPartClone->GetId() == pStuffObjTmp->GetId() );
}

void CCmdSetAttribute::_EraseBackwardHalfPart() {
	if ( !m_pStuffObjBackHalfPartClone )
		return;
	StuffObjBase* pStuffObjTmp = NULL;

	if ( !m_pEditorRoot->m_pEditorData->EraseStuffObj( m_uStuffObjInsert, &pStuffObjTmp ) ) {
		assert( FALSE );
		return;
	}
	assert( m_pStuffObjBackHalfPartClone->GetId() == pStuffObjTmp->GetId() );
}

void CCmdSetAttribute::_EraseStuffObjsNewAttri() {
	if ( m_containerStuffObjClone.size() == 0 )
		return;
	stuffobjid_container_type containerStuffObjId;
	stuffobj_container_type containerStuffObjTmp;

	_GetStuffObjsId( m_containerStuffObjClone, containerStuffObjId );
	if ( !m_pEditorRoot->m_pEditorData->EraseStuffObjs( containerStuffObjId, containerStuffObjTmp ) ) {
		assert( FALSE );
		return;
	}
	assert( m_containerStuffObjClone.size() == containerStuffObjTmp.size() );
}

void CCmdSetAttribute::_SetPickStateForStuffObjOrigin() {
	if ( !m_pPosObjPickForward || !m_pPosObjPickBackward )
		return;
	
	m_pEditorRoot->m_pEditorPickEngine->_SetPickStartPosObj( m_pPosObjPickForward->Clone() );
	m_pEditorRoot->m_pEditorPickEngine->_SetPickEndPosObj( m_pPosObjPickBackward->Clone() );
	m_pEditorRoot->m_pEditorPickEngine->_ClearLBtnDownMoveBeginPoint();
	m_pEditorRoot->m_pEditorPickEngine->_CheckPickEngineState();
	assert( m_pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS );
}

void CCmdSetAttribute::_SetPickStateForStuffObjNewAttri() {
	if ( m_containerStuffObjClone.size() == 0 )
		return;
	StuffObjBase* pStuffObj1st = NULL;
	StuffObjBase* pStuffObjLastOne = NULL;
	PosObjBase* pPosObjBegin = NULL;
	PosObjBase* pPosObjEnd = NULL;
	unsigned int uStuffObjIndex;
	unsigned int uCLIndex;
	unsigned int uXPosInCanvas;
	
	pStuffObj1st = m_containerStuffObjClone[ 0 ];
	pStuffObjLastOne = m_containerStuffObjClone[ m_containerStuffObjClone.size() - 1 ];
	if ( ( pStuffObj1st->GetSSLInfoCount() == 0 ) || ( pStuffObjLastOne->GetSSLInfoCount() == 0 ) ) {
		assert( FALSE );
		return;
	}
	// create pCaretObjBegin
	pStuffObj1st->GetBeginPos( uCLIndex, uXPosInCanvas );
	pPosObjBegin = pStuffObj1st->CreatePosObj( uCLIndex, uXPosInCanvas, m_pEditorRoot );
	if ( !pPosObjBegin ) {
		if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( pStuffObj1st->GetId(), uStuffObjIndex ) ) {
			assert( FALSE );
			return;
		}
		pPosObjBegin = new CPosObjStone( uStuffObjIndex, CPosObjStone::ESIDETYPE_LEFT );
	}
	CFuncPack fpkDelCaretObjBegin( gfnDelAnyObj< PosObjBase >, pPosObjBegin );
	// create pCaretObjEnd
	pStuffObjLastOne->GetEndPos( uCLIndex, uXPosInCanvas );
	pPosObjEnd = pStuffObjLastOne->CreatePosObj( uCLIndex, uXPosInCanvas, m_pEditorRoot );
	if ( !pPosObjEnd ) {
		if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( pStuffObjLastOne->GetId(), uStuffObjIndex ) ) {
			assert( FALSE );
			return;
		}
		pPosObjEnd = new CPosObjStone( uStuffObjIndex, CPosObjStone::ESIDETYPE_RIGHT );
	}
	CFuncPack fpkDelCaretObjEnd( gfnDelAnyObj< PosObjBase >, pPosObjEnd );
	//
	if ( !m_pPosObjPickForward || !m_pPosObjPickBackward )
		return;
	
	m_pEditorRoot->m_pEditorPickEngine->_SetPickStartPosObj( pPosObjBegin->Clone() );
	m_pEditorRoot->m_pEditorPickEngine->_SetPickEndPosObj( pPosObjEnd->Clone() );
	m_pEditorRoot->m_pEditorPickEngine->_ClearLBtnDownMoveBeginPoint();
	m_pEditorRoot->m_pEditorPickEngine->_CheckPickEngineState();
	assert( m_pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_PICK_SUCCESS );
}






