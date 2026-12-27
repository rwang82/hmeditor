#include "stdafx.h"
#include "CmdInsertStuffObjArrayToTxtSeg.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorPickEngine.h"
#include "StuffObjTxtSeg.h"
#include "CaretObjStone.h"
#include "CaretObjTxtSeg.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include <assert.h>
//
static void FillStuffObjArrayToContainer( StuffObjBase* const aryStuffObj[], unsigned int uStuffObjCount, HMEditorData::stuffobj_container_type& containerStuffObj );
static void GetStuffObjId( HMEditorData::stuffobj_container_type& containerStuffObj, HMEditorData::stuffobjid_container_type& containerStuffObjId );
static BOOL IsEqual( HMEditorData::stuffobj_container_type& containerStuffObjLHV, HMEditorData::stuffobj_container_type& containerStuffObjRHV );
//
CCmdInsertStuffObjArrayToTxtSeg::CCmdInsertStuffObjArrayToTxtSeg( HMEditorRoot* pEditorRoot, unsigned int idStuffObjId, unsigned int uPoxCharIndex, StuffObjBase* const aryStuffObj[], unsigned int uStuffObjCount )
: m_pEditorRoot( pEditorRoot )
, m_uStuffObjIndex( 0 )
, m_pStuffObjTxtSegOrigin( NULL )
, m_pStuffObjFrontHalfPartTxtSeg( NULL )
, m_pStuffObjBackHalfPartTxtSeg( NULL )
, m_uPosCharIndex( uPoxCharIndex )
, m_bExecute( FALSE ) {
	assert( m_pEditorRoot );
	StuffObjBase* pStuffObjTmp = NULL;
	// get m_uStuffObjIndex
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjIndex( idStuffObjId, m_uStuffObjIndex ) ) {
		assert( FALSE );
	}
	//
	pStuffObjTmp = m_pEditorRoot->m_pEditorData->GetStuffObj( m_uStuffObjIndex );
	assert( pStuffObjTmp && ( pStuffObjTmp->GetType() == STUFFOBJTYPE_TXTSEG ) );
	m_pStuffObjTxtSegOrigin = (CStuffObjTxtSeg*)pStuffObjTmp;
	//
	FillStuffObjArrayToContainer( aryStuffObj, uStuffObjCount, m_containerStuffObj );
}

CCmdInsertStuffObjArrayToTxtSeg::~CCmdInsertStuffObjArrayToTxtSeg() {
	if ( m_bExecute ) {
		if ( m_pStuffObjTxtSegOrigin )
			delete m_pStuffObjTxtSegOrigin;
		m_pStuffObjTxtSegOrigin = NULL;
	} else {
		_ClearAllInsertStuffObj();
		//
		if ( m_pStuffObjFrontHalfPartTxtSeg )
			delete m_pStuffObjFrontHalfPartTxtSeg;
		m_pStuffObjFrontHalfPartTxtSeg = NULL;
		//
		if ( m_pStuffObjBackHalfPartTxtSeg )
			delete m_pStuffObjBackHalfPartTxtSeg;
		m_pStuffObjBackHalfPartTxtSeg = NULL;
	}
}

void CCmdInsertStuffObjArrayToTxtSeg::_ClearAllInsertStuffObj() {
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObjTmp = NULL;

	iendStuffObj = m_containerStuffObj.end();
	for ( itStuffObj = m_containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObjTmp = *itStuffObj;
		if ( pStuffObjTmp )
			delete pStuffObjTmp;
		pStuffObjTmp = NULL;
	}
	m_containerStuffObj.clear();
}

BOOL CCmdInsertStuffObjArrayToTxtSeg::Execute() {
	if ( m_containerStuffObj.size() == 0 ) {
		return FALSE;
	}
	if ( m_bExecute ) return TRUE;
	// refuse before the origin segment leaves the document: an object the data
	// layer will not take (a picture whose file did not load) must not cost
	// the text it was about to be inserted into. The destructor frees the
	// refused objects; the origin segment is still in the document.
	for ( unsigned int uIndexCheck = 0; uIndexCheck < m_containerStuffObj.size(); ++uIndexCheck ) {
		if ( !HMEditorData::IsStuffObjInsertable( m_containerStuffObj[ uIndexCheck ] ) )
			return FALSE;
	}
	unsigned int uCharCount;
	StuffObjBase* pStuffObjTmp = NULL;
	StuffObjBase* pStuffObjInsertLastOne = NULL;
	CStuffObjTxtSeg* pStuffObjOrigin = NULL;
	string_type strFrontPart = _T("");
	string_type strBackPart = _T("");
	string_type strOrigin;
	CaretObjBase* pNewCaretObj = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	unsigned int uSSLInfoCount;
	HMEditorData::stuffobj_container_type containerStuffObjInsert;
	unsigned int uXHitTest = 0;
	
	strOrigin = m_pStuffObjTxtSegOrigin->GetTxtData();
	uCharCount = strOrigin.length();
	assert( m_uPosCharIndex <= uCharCount );
	if ( m_uPosCharIndex > uCharCount ) return FALSE;
	strFrontPart.append( strOrigin.c_str(), m_uPosCharIndex );
	if ( m_uPosCharIndex < uCharCount ) {
		strBackPart.append( strOrigin.c_str() + m_uPosCharIndex, uCharCount - m_uPosCharIndex );
	}
	pStuffObjInsertLastOne = m_containerStuffObj[ m_containerStuffObj.size() - 1 ];
		
	//
	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	pEditorCanvas->AddStopUpdate2ViewRefCount();
	CMemFuncPack mfpkReleaseStopUpdate2ViewRefCount( pEditorCanvas, &HMEditorCanvas::ReleaseStopUpdate2ViewRefCount );
	//
	m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkCaretEngineExitNeutralGear( m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();

	// remove origin CStuffObjTxtSeg
	if ( !m_pEditorRoot->m_pEditorData->EraseStuffObj( m_uStuffObjIndex, &pStuffObjTmp ) ) {
		assert( FALSE );
		return FALSE;
	}
	assert( pStuffObjTmp );
	pStuffObjOrigin = (CStuffObjTxtSeg*)pStuffObjTmp;
	assert( m_pStuffObjTxtSegOrigin == pStuffObjOrigin );
	if ( pStuffObjOrigin != m_pStuffObjTxtSegOrigin ) {
		assert( FALSE );
		return FALSE;
	}

	//
	if ( strBackPart.length() > 0 ) {

		if ( !m_pStuffObjBackHalfPartTxtSeg ) {
			pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
			m_pStuffObjBackHalfPartTxtSeg = new CStuffObjTxtSeg( strBackPart, pStuffObjOrigin->GetFontId(), pStuffObjOrigin->GetTxtClr(), pEditorCanvas, pStuffObjOrigin->GetZoomScale() );
		}
		if ( !m_pEditorRoot->m_pEditorData->InsertStuffObj( m_uStuffObjIndex, m_pStuffObjBackHalfPartTxtSeg ) ) {
			goto err;
		}
	}

	//
	if ( strFrontPart.length() == 0 ) {
		mfpkReleaseStopUpdate2ViewRefCount.Do();
		mfpkCaretEngineExitNeutralGear.Do();
	}

	if ( !m_pEditorRoot->m_pEditorData->InsertStuffObjs( m_uStuffObjIndex, m_containerStuffObj ) ) {
		goto err;
	}

	//
	if ( strFrontPart.length() > 0 ) {
		mfpkReleaseStopUpdate2ViewRefCount.Do();
		mfpkCaretEngineExitNeutralGear.Do();
		if ( !m_pStuffObjFrontHalfPartTxtSeg ) {
			pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
			m_pStuffObjFrontHalfPartTxtSeg = new CStuffObjTxtSeg( strFrontPart, pStuffObjOrigin->GetFontId(), pStuffObjOrigin->GetTxtClr(), pEditorCanvas, pStuffObjOrigin->GetZoomScale() );
		}
		if ( !m_pEditorRoot->m_pEditorData->InsertStuffObj( m_uStuffObjIndex, m_pStuffObjFrontHalfPartTxtSeg ) ) {
			goto err;
		}
	}

	//adjust caret position.
	uSSLInfoCount = pStuffObjInsertLastOne->GetSSLInfoCount();
	if ( uSSLInfoCount > 0 ) {
		StuffSegmentLocationInfo* pSSLInfo = NULL;

		pSSLInfo = pStuffObjInsertLastOne->GetSSLInfo( uSSLInfoCount - 1 );
		uXHitTest = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
		pNewCaretObj = pStuffObjInsertLastOne->CreateCaretObj( pSSLInfo->m_uLineIndex, uXHitTest, m_pEditorRoot );
		if ( !pNewCaretObj )
			pNewCaretObj = new CaretObjStone( m_pEditorRoot, ( pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace ), pStuffObjInsertLastOne->GetId(), CaretObjStone::ESIDETYPE_BACKWORD );
		m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );
	} else {
		assert( FALSE );
	}

	m_bExecute = TRUE;
	return TRUE;

err:
	if ( pNewCaretObj )
		delete pNewCaretObj;
	pNewCaretObj = NULL;

	m_bExecute = FALSE;
	return FALSE;
}

BOOL CCmdInsertStuffObjArrayToTxtSeg::Rollback() {
	if ( !m_bExecute ) return TRUE;
	assert( m_pStuffObjTxtSegOrigin );
	if ( !m_pStuffObjTxtSegOrigin )
		return FALSE;
	unsigned int uCharCount;
	StuffObjBase* pStuffObjTmp = NULL;
	CaretObjBase* pNewCaretObj = NULL;
	unsigned int uXPosHitTest = 0;
	unsigned int uCLIndexCharLeft = 0;
	HMEditorCanvas* pEditorCanvas = NULL;
	BOOL bIsCaretVisible = FALSE;
	HMEditorData::stuffobjid_container_type containerStuffObjIdInsert;
	HMEditorData::stuffobj_container_type containerStuffObjTmp;


	uCharCount = m_pStuffObjTxtSegOrigin->GetTxtData().length();
	assert( uCharCount > 0 );

	//
	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	pEditorCanvas->AddStopUpdate2ViewRefCount();
	CMemFuncPack mfpkReleaseStopUpdate2ViewRefCount( pEditorCanvas, &HMEditorCanvas::ReleaseStopUpdate2ViewRefCount );
	//
	m_pEditorRoot->m_pEditorCaretEngine->EnterNeutralGear();
	CMemFuncPack mfpkCaretEngineExitNeutralGear( m_pEditorRoot->m_pEditorCaretEngine, &HMEditorCaretEngine::ExitNeutralGear );
	//
	m_pEditorRoot->m_pEditorPickEngine->CancelPick();

	// delete front half part.
	if ( m_uPosCharIndex != 0 ) { 
		if ( !m_pEditorRoot->m_pEditorData->EraseStuffObj( m_uStuffObjIndex, &pStuffObjTmp ) ) {
			assert( FALSE );
			return FALSE;
		}
		assert( pStuffObjTmp == m_pStuffObjFrontHalfPartTxtSeg );
		pStuffObjTmp = NULL;
	}

	// erase m_containerStuffObj object.
	GetStuffObjId( m_containerStuffObj, containerStuffObjIdInsert );
	if ( !m_pEditorRoot->m_pEditorData->EraseStuffObjs( containerStuffObjIdInsert, containerStuffObjTmp ) ) {
		assert( FALSE );
		return FALSE;
	}
	assert( IsEqual( containerStuffObjTmp, m_containerStuffObj ) );
	
	// delete back half part.
	if ( m_uPosCharIndex < uCharCount ) {
		if ( !m_pEditorRoot->m_pEditorData->EraseStuffObj( m_uStuffObjIndex, &pStuffObjTmp ) ) {
			assert( FALSE );
			return FALSE;
		}
		assert( (CStuffObjTxtSeg*)pStuffObjTmp == m_pStuffObjBackHalfPartTxtSeg );
		pStuffObjTmp= NULL;
	}

	mfpkReleaseStopUpdate2ViewRefCount.Do();
	mfpkCaretEngineExitNeutralGear.Do();

	// insert origin CStuffObjTxtSeg.
	if ( !m_pEditorRoot->m_pEditorData->InsertStuffObj( m_uStuffObjIndex, m_pStuffObjTxtSegOrigin ) ) {
		assert( FALSE );
		return FALSE;
	}

	//adjust caret position to origin.
	if ( !m_pStuffObjTxtSegOrigin->GetCharLeftPos( m_uPosCharIndex, uXPosHitTest, uCLIndexCharLeft ) ) {
		assert( FALSE );
		return FALSE;
	}
	pNewCaretObj = new CaretObjTxtSeg( m_pEditorRoot, uXPosHitTest, m_pStuffObjTxtSegOrigin->GetId(), m_uPosCharIndex, uCLIndexCharLeft );
	m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( pNewCaretObj );

	m_bExecute = FALSE;
	return TRUE;
}

void FillStuffObjArrayToContainer( StuffObjBase* const aryStuffObj[], unsigned int uStuffObjCount, HMEditorData::stuffobj_container_type& containerStuffObj ) {
	if ( !aryStuffObj || uStuffObjCount == 0 )
		return;
	containerStuffObj.clear();
	for ( unsigned int uIndex = 0; uIndex<uStuffObjCount; ++uIndex ) {
		containerStuffObj.push_back( aryStuffObj[ uIndex ] );
	}
}

void GetStuffObjId( HMEditorData::stuffobj_container_type& containerStuffObj, HMEditorData::stuffobjid_container_type& containerStuffObjId ) {
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObjTmp = NULL;

	containerStuffObjId.clear();
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObjTmp = *itStuffObj;
		containerStuffObjId.push_back( pStuffObjTmp->GetId() );
	}
}

BOOL IsEqual( HMEditorData::stuffobj_container_type& containerStuffObjLHV, HMEditorData::stuffobj_container_type& containerStuffObjRHV ) {
	if ( containerStuffObjLHV.size() != containerStuffObjRHV.size() )
		return FALSE;
	StuffObjBase* pStuffObjLHV = NULL;
	StuffObjBase* pStuffObjRHV = NULL;
	unsigned int uStuffObjCount;

	uStuffObjCount = containerStuffObjLHV.size();
	for ( unsigned int uStuffObjIndex = 0; uStuffObjIndex<uStuffObjCount; ++uStuffObjIndex ) {
		pStuffObjLHV = containerStuffObjLHV[ uStuffObjIndex ];
		pStuffObjRHV = containerStuffObjRHV[ uStuffObjIndex ];
		if ( pStuffObjLHV != pStuffObjRHV )
			return FALSE;
	}
	return TRUE;
}