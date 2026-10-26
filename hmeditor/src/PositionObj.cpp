 #include "stdafx.h"
#include "PositionObj.h"
#include "StuffObjBase.h"
#include "StuffObjTxtSeg.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorController.h"
#include "CmdInsertStuffObjArrayToTxtSeg.h"
#include "CmdInsertStuffObjArray.h"
#include <assert.h>
//////////////////////////////////////////////////////////////////////////
PosObjBase::PosObjBase()
{}
//
PosObjBase::~PosObjBase() {

}
//
//
BOOL PosObjBase::IsEqual( const PosObjBase* pPosObjDest, const HMEditorRoot* pEditorRoot ) const{
	if ( !pPosObjDest || !pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uCLIndexCur;
	unsigned int uXPosInCanvasCur;
	unsigned int uStuffObjHeightCur;
	unsigned int uCLIndexDest;
	unsigned int uXPosInCanvasDest;
	unsigned int uStuffObjHeightDest;

	if ( !GetPosition( uCLIndexCur, uXPosInCanvasCur, uStuffObjHeightCur, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !pPosObjDest->GetPosition( uCLIndexDest, uXPosInCanvasDest, uStuffObjHeightDest, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}

	return ( uCLIndexCur == uCLIndexDest ) && ( uXPosInCanvasCur == uXPosInCanvasDest );
}
//
BOOL PosObjBase::IsLessEqual( const PosObjBase* pPosObjDest, const HMEditorRoot* pEditorRoot ) const {
	if ( !pPosObjDest || !pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uCLIndexCur;
	unsigned int uXPosInCanvasCur;
	unsigned int uStuffObjHeightCur;
	unsigned int uCLIndexDest;
	unsigned int uXPosInCanvasDest;
	unsigned int uStuffObjHeightDest;

	if ( !GetPosition( uCLIndexCur, uXPosInCanvasCur, uStuffObjHeightCur, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !pPosObjDest->GetPosition( uCLIndexDest, uXPosInCanvasDest, uStuffObjHeightDest, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	if ( uCLIndexCur < uCLIndexDest ) 
		return TRUE;
	else if ( uCLIndexCur == uCLIndexDest )
		return uXPosInCanvasCur <= uXPosInCanvasDest;
	else if ( uCLIndexCur > uCLIndexDest )
		return FALSE;
	else {
		assert( FALSE );
		return FALSE;
	}

	assert( FALSE );
	return FALSE;
}
//////////////////////////////////////////////////////////////////////////
CPosObjTxtSeg::CPosObjTxtSeg( unsigned int uStuffObjId, unsigned int uPosCharIndex, unsigned int uCLIndexWeak )
: m_uStuffObjId( uStuffObjId )
, m_uPosCharIndex( uPosCharIndex )
, m_uCLIndexWeak( uCLIndexWeak ) {
}
//
CPosObjTxtSeg::~CPosObjTxtSeg() {

}
PosObjBase* CPosObjTxtSeg::Clone() const {
	return new CPosObjTxtSeg( m_uStuffObjId, m_uPosCharIndex, m_uCLIndexWeak );
}
//
BOOL CPosObjTxtSeg::InsertStuffObj( HMEditorRoot* pEditorRoot, StuffObjBase* pStuffObjInsert ) const {
	if ( !pEditorRoot || !pStuffObjInsert ) { 
		assert( FALSE );
		return FALSE;
	}
	StuffObjBase* aryStuffObj[ 1 ];
	unsigned int uStuffObjCount;
	
	aryStuffObj[ 0 ] = pStuffObjInsert;
	uStuffObjCount = 1;
	return pEditorRoot->m_pEditorController->ExecuteCmd< CCmdInsertStuffObjArrayToTxtSeg >( pEditorRoot, m_uStuffObjId, m_uPosCharIndex, aryStuffObj, uStuffObjCount );
}
//
BOOL CPosObjTxtSeg::InsertStuffObjs( HMEditorRoot* pEditorRoot, StuffObjBase* aryStuffObj[], unsigned int uStuffObjCount ) const {
	if ( !pEditorRoot || !aryStuffObj || ( uStuffObjCount == 0 ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	return pEditorRoot->m_pEditorController->ExecuteCmd< CCmdInsertStuffObjArrayToTxtSeg >( pEditorRoot, m_uStuffObjId, m_uPosCharIndex, aryStuffObj, uStuffObjCount );
}
//
BOOL CPosObjTxtSeg::MoveStep( ENUMDIRECTIONTYPE eDirection, HMEditorRoot* pEditorRoot ) {
	unsigned int uCLIndex;
	unsigned int uXPosInCanvas;

	switch ( eDirection )
	{
	case EDIRECTION_LEFT:
		{
			if ( m_uPosCharIndex == 0 )
				return FALSE;
			// move
			--m_uPosCharIndex;
			// calc m_uCLIndexWeak
			if ( !_GetPosition( uCLIndex, uXPosInCanvas, pEditorRoot ) ) {
				assert( FALSE );
				return FALSE;
			}
			m_uCLIndexWeak = uCLIndex;
			return TRUE;
		}
		break;
	case EDIRECTION_RIGHT:
		{
			if ( !pEditorRoot ) {
				assert( FALSE );
				return FALSE;
			}
			unsigned int uStuffObjId;
			StuffObjBase* pStuffObj = NULL;
			CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
			unsigned int uLenTxtSeg = 0;

			uStuffObjId = GetStuffObjId();
			if ( !pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjId, &pStuffObj ) ) {
				assert( FALSE );
				return FALSE;
			}
			if ( pStuffObj->GetType() != STUFFOBJTYPE_TXTSEG ) {
				assert( FALSE );
				return FALSE;
			}
			pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObj;
			uLenTxtSeg = pStuffObjTxtSeg->GetTxtData().length();
			if ( m_uPosCharIndex >= uLenTxtSeg ) {
				return FALSE;
			}
			// move
			++m_uPosCharIndex;

			// calc m_uCLIndexWeak
			if ( !_GetPosition( uCLIndex, uXPosInCanvas, pEditorRoot ) ) {
				assert( FALSE );
				return FALSE;
			}
			if ( uXPosInCanvas != 0 )
				m_uCLIndexWeak = uCLIndex;
			return TRUE;
		}
		break;
	default:
		break;
	}
	
	assert( FALSE );
	return FALSE;
}
//
BOOL CPosObjTxtSeg::_GetPosition( unsigned int& uCLIndex, unsigned int& uXPosInCanvas, HMEditorRoot* pEditorRoot ) const {
	assert( pEditorRoot );
	StuffObjBase* pStuffObj = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	unsigned int uXPosCharLeft = 0;
	unsigned int uCLIndexCharLeft = 0;
	CanvasLineInfo* pCLInfo = NULL;

	if ( !pEditorRoot->m_pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObj ) )
		return FALSE;
	if ( !pStuffObj ) {
		assert( FALSE );
		return FALSE;
	}
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObj;
	if ( !pStuffObjTxtSeg->GetCharLeftPos( m_uPosCharIndex, uXPosCharLeft, uCLIndexCharLeft ) )
		return FALSE;
	//
	uCLIndex = uCLIndexCharLeft;
	uXPosInCanvas = uXPosCharLeft;
	return TRUE;
}
//
BOOL CPosObjTxtSeg::GetPosition( unsigned int& uCLIndex, unsigned int& uXPosInCanvas, unsigned int& uStuffObjHeight, const HMEditorRoot* pEditorRoot ) const {
	assert( pEditorRoot );
	StuffObjBase* pStuffObj = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	unsigned int uXPosCharLeft = 0;
	unsigned int uCLIndexCharLeft = 0;
	CanvasLineInfo* pCLInfo = NULL;
	
	if ( !pEditorRoot->m_pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObj ) )
		return FALSE;
	if ( !pStuffObj ) {
		assert( FALSE );
		return FALSE;
	}
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObj;
	if ( !pStuffObjTxtSeg->GetCharLeftPos( m_uPosCharIndex, uXPosCharLeft, uCLIndexCharLeft ) )
		return FALSE;
	if ( ( uXPosCharLeft == 0 ) && ( m_uCLIndexWeak + 1 == uCLIndexCharLeft ) ) {
		pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( m_uCLIndexWeak );
		if ( !pCLInfo ) {
			assert( FALSE );
			return FALSE;
		}
		uCLIndex = m_uCLIndexWeak;
		uXPosInCanvas = pCLInfo->m_uEndPosition;
		uStuffObjHeight = pStuffObjTxtSeg->GetHeight();
		return TRUE;
	} else {
		//
		uCLIndex = uCLIndexCharLeft;
		uXPosInCanvas = uXPosCharLeft;
		uStuffObjHeight = pStuffObjTxtSeg->GetHeight();
		return TRUE;
	}
	assert( FALSE );
	return FALSE;
}
//
BOOL CPosObjTxtSeg::HitTest( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const {
	BOOL bRes;

	bRes = pEditorRoot->m_pEditorData->GetStuffObjIndex( m_uStuffObjId, uStuffObjIndex );
	assert( bRes );
	return bRes;
}
//
BOOL CPosObjTxtSeg::GetPickStartStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const {
	StuffObjBase* pStuffObjHitTest = NULL;
	CStuffObjTxtSeg* pStuffObjTxtSeg = NULL;
	unsigned int uStuffObjIndexTmp;
	
	if ( !pEditorRoot->m_pEditorData->GetStuffObjIndex( m_uStuffObjId, uStuffObjIndexTmp ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !pEditorRoot->m_pEditorData->GetStuffObjById( m_uStuffObjId, &pStuffObjHitTest ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !pStuffObjHitTest ) {
		assert( FALSE );
		return FALSE;
	}
	pStuffObjTxtSeg = (CStuffObjTxtSeg*)pStuffObjHitTest;
	//
	
	if ( m_uPosCharIndex == pStuffObjTxtSeg->GetTxtData().length() ) {
		uStuffObjIndex = uStuffObjIndexTmp + 1;
	} else {
		uStuffObjIndex = uStuffObjIndexTmp;
	}
	
	return TRUE;
}
//
BOOL CPosObjTxtSeg::GetPickEndStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const {
	StuffObjBase* pStuffObjHitTest = NULL;
	unsigned int uStuffObjIndexTmp;

	if ( !pEditorRoot->m_pEditorData->GetStuffObjIndex( m_uStuffObjId, uStuffObjIndexTmp ) ) {
		assert( FALSE );
		return FALSE;
	}
	//
	if ( m_uPosCharIndex == 0 ) {
		if ( uStuffObjIndexTmp == 0 )
			uStuffObjIndex = 0;
		else 
			uStuffObjIndex = uStuffObjIndexTmp - 1;
	} else
		uStuffObjIndex = uStuffObjIndexTmp;

	return TRUE;
} 
//////////////////////////////////////////////////////////////////////////
CPosObjStone::CPosObjStone( unsigned int uStuffObjIndex, ENUMSIDETYPE eSide ) 
: m_uStuffObjIndex( uStuffObjIndex )
, m_eSide( eSide )
{
}
//
CPosObjStone::~CPosObjStone() {}
//
PosObjBase* CPosObjStone::Clone() const {
	return new CPosObjStone( m_uStuffObjIndex, m_eSide );
}
//
BOOL CPosObjStone::InsertStuffObj( HMEditorRoot* pEditorRoot, StuffObjBase* pStuffObjInsert ) const {
	if ( !pEditorRoot || !pStuffObjInsert ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uStuffObjInsertIndex;
	StuffObjBase* aryStuffObj[ 1 ];
	unsigned int uStuffObjCount;

	if ( m_eSide == CPosObjStone::ESIDETYPE_LEFT )
		uStuffObjInsertIndex = m_uStuffObjIndex;
	else
		uStuffObjInsertIndex = m_uStuffObjIndex + 1;
	
	aryStuffObj[ 0 ] = pStuffObjInsert;
	uStuffObjCount = 1;
	return pEditorRoot->m_pEditorController->ExecuteCmd< CCmdInsertStuffObjArray >( pEditorRoot, uStuffObjInsertIndex, aryStuffObj, uStuffObjCount );
}
//
BOOL CPosObjStone::InsertStuffObjs( HMEditorRoot* pEditorRoot, StuffObjBase* aryStuffObj[], unsigned int uStuffObjCount ) const {
	if ( !pEditorRoot || !aryStuffObj || ( uStuffObjCount == 0 ) ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uStuffObjInsertIndex;

	if ( m_eSide == CPosObjStone::ESIDETYPE_LEFT )
		uStuffObjInsertIndex = m_uStuffObjIndex;
	else
		uStuffObjInsertIndex = m_uStuffObjIndex + 1;

	return pEditorRoot->m_pEditorController->ExecuteCmd< CCmdInsertStuffObjArray >( pEditorRoot, uStuffObjInsertIndex, aryStuffObj, uStuffObjCount );
}
//
BOOL CPosObjStone::MoveStep( ENUMDIRECTIONTYPE eDirection, HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot )
		return FALSE;
	unsigned int uStuffObjCount;

	uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
	if ( m_uStuffObjIndex == uStuffObjCount ) {
		if ( m_eSide == ESIDETYPE_RIGHT ) {
			assert( FALSE );
			return FALSE;
		}
		return FALSE;
	}

	switch ( m_eSide )
	{
	case ESIDETYPE_LEFT:
		{
			if ( eDirection == EDIRECTION_RIGHT ) {
				m_eSide = ESIDETYPE_RIGHT;
				return TRUE;
			} else 
				return FALSE;
		}
		break;
	case ESIDETYPE_RIGHT:
		{
			if ( eDirection == EDIRECTION_LEFT ) {
				m_eSide = ESIDETYPE_LEFT;
				return TRUE;
			} else
				return FALSE;
		}
		break;
	default:
		break;
	}
	assert( FALSE );
	return FALSE;
}
//
BOOL CPosObjStone::GetPosition( unsigned int& uCLIndex, unsigned int& uXPosInCanvas, unsigned int& uStuffObjHeight, const HMEditorRoot* pEditorRoot ) const {
	unsigned int uStuffObjCount;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLCount = 0;

	uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
	if ( m_uStuffObjIndex == uStuffObjCount ) {
		if ( m_eSide == ESIDETYPE_RIGHT ) {
			assert( FALSE );
			return FALSE;
		}
		pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetEndLineInfo();
		if ( !pCLInfo ) {
			assert( FALSE );
			return FALSE;
		}
		uCLCount = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
		if ( uCLCount == 0 ) {
			assert( FALSE );
			return FALSE;
		}
		//
		uCLIndex = uCLCount - 1;
		uXPosInCanvas = pCLInfo->m_uEndPosition;
		if ( uStuffObjCount == 0 )
			uStuffObjHeight = pCLInfo->m_uHeight;
		else {
			StuffObjBase* pStuffObj = NULL;
			pStuffObj = pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjCount - 1 );
			uStuffObjHeight = pStuffObj->GetHeight();
		}
		return TRUE;
	} else {
		StuffObjBase* pStuffObj = NULL;
		const StuffSegmentLocationInfo* pSSLInfo = NULL;

		pStuffObj = pEditorRoot->m_pEditorData->GetStuffObj( m_uStuffObjIndex );
		if ( !pStuffObj ) {
			assert( FALSE );
			return FALSE;
		}
		if ( pStuffObj->GetSSLInfoCount() == 0 ) {
			assert( FALSE );
			return FALSE;
		}

		switch ( m_eSide )
		{
		case ESIDETYPE_LEFT:
			{
				pSSLInfo = pStuffObj->GetSSLInfo( 0 );

				if ( pStuffObj->GetType() == STUFFOBJTYPE_LINEFEED ) {
					if ( pSSLInfo->m_uLineIndex == 0 ) {
						assert( FALSE );
						return FALSE;
					}

					uCLIndex = pSSLInfo->m_uLineIndex - 1;
					pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
					if ( !pCLInfo ) {
						assert( FALSE );
						return FALSE;
					}
					uXPosInCanvas = pCLInfo->m_uEndPosition;
					uStuffObjHeight = pStuffObj->GetHeight();
					return TRUE;
				} else {
					//
					uCLIndex = pSSLInfo->m_uLineIndex;
					uXPosInCanvas = pSSLInfo->m_uPosStart;
					uStuffObjHeight = pStuffObj->GetHeight();
					return TRUE;
				}
			}
			break;
		case ESIDETYPE_RIGHT:
			{
				pSSLInfo = pStuffObj->GetSSLInfo( pStuffObj->GetSSLInfoCount() - 1 );
				//
				uCLIndex = pSSLInfo->m_uLineIndex;
				uXPosInCanvas = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
				uStuffObjHeight = pStuffObj->GetHeight();

				return TRUE;
			}
			break;
		default:
			{
				assert( FALSE );
				return FALSE;
			}
			break;
		}
	}

	assert( FALSE );
	return FALSE;
}
//
BOOL CPosObjStone::HitTest( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const {
	uStuffObjIndex = m_uStuffObjIndex;
	return TRUE;
}
//
BOOL CPosObjStone::GetPickStartStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	switch ( this->m_eSide )
	{
	case ESIDETYPE_LEFT:
		{
			uStuffObjIndex = m_uStuffObjIndex;
			return TRUE;
		}
		break;
	case ESIDETYPE_RIGHT:
		{
			unsigned int uStuffObjCount;

			uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
			if ( uStuffObjIndex == uStuffObjCount ) {
				assert( FALSE );
				return FALSE;  
			}
			uStuffObjIndex = m_uStuffObjIndex+1;
			return TRUE;
		}
		break;
	default:
		break;
	}
	
	assert( FALSE );
	return FALSE;
}
//
BOOL CPosObjStone::GetPickEndStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	switch ( this->m_eSide )
	{
	case ESIDETYPE_LEFT:
		{
			if ( m_uStuffObjIndex == 0 ) {
				uStuffObjIndex = 0;
			} else {
				uStuffObjIndex = m_uStuffObjIndex - 1;
			}
			return TRUE;
		}
		break;
	case ESIDETYPE_RIGHT:
		{
			unsigned int uStuffObjCount;

			uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
			if ( m_uStuffObjIndex >= uStuffObjCount ) {
				assert( FALSE );
				return FALSE;
			} 
			uStuffObjIndex = m_uStuffObjIndex;
			return TRUE;
		}
		break;
	default:
		break;
	}

	assert( FALSE );
	return FALSE;
}
//////////////////////////////////////////////////////////////////////////
CPosObjBegin::CPosObjBegin( )
{}
//
CPosObjBegin::~CPosObjBegin() {}
//
PosObjBase* CPosObjBegin::Clone() const{
	return new CPosObjBegin();
}
//
BOOL CPosObjBegin::InsertStuffObj( HMEditorRoot* pEditorRoot, StuffObjBase* pStuffObjInsert ) const {
	if ( !pEditorRoot || !pStuffObjInsert ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uStuffObjIndex;
	StuffObjBase* aryStuffObj[ 1 ];
	unsigned int uStuffObjCount;
	
	uStuffObjIndex = 0;
	aryStuffObj[ 0 ] = pStuffObjInsert;
	uStuffObjCount = 1;
	return pEditorRoot->m_pEditorController->ExecuteCmd< CCmdInsertStuffObjArray >( pEditorRoot, uStuffObjIndex, aryStuffObj, uStuffObjCount );
}
//
BOOL CPosObjBegin::InsertStuffObjs( HMEditorRoot* pEditorRoot, StuffObjBase* aryStuffObj[], unsigned int uStuffObjCount ) const {
	if ( !pEditorRoot || !aryStuffObj || uStuffObjCount == 0 ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uStuffObjIndex;
	
	uStuffObjIndex = 0;
	return pEditorRoot->m_pEditorController->ExecuteCmd< CCmdInsertStuffObjArray >( pEditorRoot, uStuffObjIndex, aryStuffObj, uStuffObjCount );
}
//
BOOL CPosObjBegin::MoveStep( ENUMDIRECTIONTYPE eDirection, HMEditorRoot* pEditorRoot ) {
	switch ( eDirection )
	{
	case EDIRECTION_LEFT:
		{
			return TRUE;
		}
		break;
	case EDIRECTION_RIGHT:
		{
			return FALSE;
		}
		break;
	default:
		break;
	}
	assert( FALSE );
	return FALSE;
}
//
BOOL CPosObjBegin::GetPosition( unsigned int& uCLIndex, unsigned int& uXPosInCanvas, unsigned int& uStuffObjHeight, const HMEditorRoot* pEditorRoot ) const {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uStuffObjCount;

	uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
	//
	uCLIndex = 0;
	uXPosInCanvas = 0;
	if ( uStuffObjCount == 0 ) {
		const CanvasLineInfo* pCLInfo = NULL;

		pCLInfo = pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( 0 );
		if ( pCLInfo ) {
			uStuffObjHeight = pCLInfo->m_uHeight;
		} else {
			assert( FALSE );
			uStuffObjHeight = 0;
		}
	} else {
		StuffObjBase* pStuffObj = NULL;

		pStuffObj = pEditorRoot->m_pEditorData->GetStuffObj( 0 );
		if ( pStuffObj )
			uStuffObjHeight = pStuffObj->GetHeight();
		else {
			assert( FALSE );
			uStuffObjHeight = 0;
		}
	}
	return TRUE;
}
//
BOOL CPosObjBegin::HitTest( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const{
	if ( !pEditorRoot ) return FALSE;
	if ( pEditorRoot->m_pEditorData->GetStuffObjCount() == 0 ) return FALSE;
	
	uStuffObjIndex = 0;
	return TRUE;
}

BOOL CPosObjBegin::GetPickStartStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const {
	if ( !pEditorRoot ) return FALSE;
	if ( pEditorRoot->m_pEditorData->GetStuffObjCount() == 0 ) return FALSE;

	uStuffObjIndex = 0;
	return TRUE;	
}

BOOL CPosObjBegin::GetPickEndStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const {
	if ( !pEditorRoot ) return FALSE;
	if ( pEditorRoot->m_pEditorData->GetStuffObjCount() == 0 ) return FALSE;

	uStuffObjIndex = 0;
	return TRUE;
}