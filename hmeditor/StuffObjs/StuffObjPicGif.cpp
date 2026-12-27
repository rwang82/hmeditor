#include "stdafx.h"
#include "StuffObjPicGif.h"
#include "PicObjDepositoryTS.h"
#include "PicObjGif.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorData.h"
#include "HMEditorDefs.h"
#include "PositionObj.h"
#include "DataExportJson.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include <assert.h>

CStuffObjPicGif::CStuffObjPicGif( const string_type& strFilePath, unsigned int uZoomScale )
: m_uPicGifId( TSPICOBJID_INVALID )
, m_uLength( 0 )
, m_uHeight( 0 )
, m_bSelected( FALSE )
, m_uZoomScaleCur( uZoomScale )
, m_uFrameIndexCur( 0 ) {
	unsigned int uPicGifIdTmp = 0;
	
	//
	if ( !TSPICOBJDEPOSITORY_INSTANCE->CreatePicObj( strFilePath, uPicGifIdTmp ) )
		return;
	m_uPicGifId = uPicGifIdTmp;
}

CStuffObjPicGif::~CStuffObjPicGif() {
	//
	TSPICOBJDEPOSITORY_INSTANCE->DestroyPicObj( m_uPicGifId );
}

unsigned int CStuffObjPicGif::GetHeight() { return m_uHeight; }

unsigned int CStuffObjPicGif::GetLength() { return m_uLength; }

BOOL CStuffObjPicGif::IsValid() const {
	// the same test _GetDisplayPicSize applies: loaded, and a GIF
	if ( m_uPicGifId == TSPICOBJID_INVALID )
		return FALSE;
	PicObjBase* pPicObj = NULL;
	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicGifId, &pPicObj ) )
		return FALSE;
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicGifId );
	if ( !pPicObj || !pPicObj->IsValid() || ( pPicObj->GetType() != PICOBJTYPE_GIF ) )
		return FALSE;
	return TRUE;
}

BOOL CStuffObjPicGif::GetPicFilePath( std::basic_string< TCHAR >& tstrImageFilePath ) {
	PicObjBase* pPicObjBase = NULL;

	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicGifId, &pPicObjBase ) ) {
		return FALSE;
	}
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicGifId );
	//
	tstrImageFilePath = pPicObjBase->GetFilePath();
	return TRUE;
}


void CStuffObjPicGif::Draw1Frame( HMEditorRoot* pEditorRoot, PicGifObject* pPicGifObj, unsigned int uFrameIndex, BOOL bUpdate2View ) {
	if ( !pEditorRoot || !pPicGifObj )
		return;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	RECT rcInCanvas;

	pEditorLayoutEngine = pEditorRoot->m_pEditorLayoutEngine;
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	//
	assert( m_containerSLInfo.size() == 1 );
	if ( !_GetRect( pEditorLayoutEngine, m_containerSLInfo[0], rcInCanvas ) )
		return;
	assert( m_uLength == ( rcInCanvas.right - rcInCanvas.left ) );
	assert( m_uHeight == ( rcInCanvas.bottom - rcInCanvas.top ) );
	if ( !pPicGifObj->SetCurFrameIndex( uFrameIndex ) ) {
		assert( FALSE );	
		return;
	} 
	pEditorCanvas->FillRect( rcInCanvas, pEditorCanvas->GetBkColor(), FALSE );
	pEditorCanvas->DrawImage( pPicGifObj->GetImage(), rcInCanvas, m_bSelected ? FALSE : bUpdate2View );
	
	if ( m_bSelected ) {
		pEditorCanvas->InvertRect( rcInCanvas, bUpdate2View );
	}	
	
	//
	m_uFrameIndexCur = uFrameIndex;
}

BOOL CStuffObjPicGif::CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObjBegin || !pPosObjEnd || !pEditorRoot || !ppStuffObjClone ) {
		assert( FALSE );
		return FALSE;
	}
	PicObjBase* pPicObj = NULL;
	string_type strPicGifFilePath;

	if ( !IsInRange( pPosObjBegin, pPosObjEnd, pEditorRoot ) )
		return FALSE;
	//
	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicGifId, &pPicObj ) ) 
		return FALSE;
	strPicGifFilePath = pPicObj->GetFilePath();
	TSPICOBJDEPOSITORY_INSTANCE->ReleasePicObj( m_uPicGifId );
	
	*ppStuffObjClone = new CStuffObjPicGif( strPicGifFilePath, m_uZoomScaleCur );
	return TRUE;
}

void CStuffObjPicGif::Accept( CDataExportJson* pDataExport ) const {
	if ( !pDataExport || !pDataExport->m_pPosObjForward || !pDataExport->m_pPosObjBackward ) {
		assert( FALSE );
		return;
	}
	Json::Value nodeImage;
	Json::Value nodeData;
	Json::Value nodePicFilePath;
	PicObjBase* pPicObj = NULL;
	SIZE sizePic;

	if ( !IsInRange( pDataExport->m_pPosObjForward, pDataExport->m_pPosObjBackward, pDataExport->m_pEditorRoot ) )
		return;
	//
	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicGifId, &pPicObj ) )
		return;
	sizePic = pPicObj->GetSize();
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicGifId );	
	FillTStringToJsonNode( nodePicFilePath, pPicObj->GetFilePath() );
	nodeData["filepath"] = nodePicFilePath;
	nodeData[ "rawwidth" ] = sizePic.cx;
	nodeData[ "rawheight" ] = sizePic.cy;
	nodeImage["type"] = "image";
	nodeImage["data"] = nodeData;
	//
	Json::Value& aryDatas = pDataExport->GetDatasNode();
	aryDatas.append( nodeImage );
}

void CStuffObjPicGif::Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View ) {
	if ( !pEditorRoot || !pEditorCanvas ) {
		assert( FALSE );
		return;
	}

	PicObjBase* pPicObjTmp = NULL;
	PicGifObject* pPicGifObj = NULL;
	RECT rcInCanvas;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;

	//
	pEditorLayoutEngine = pEditorRoot->m_pEditorLayoutEngine;
	// get pPicGifObj
	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicGifId, &pPicObjTmp ) ) {
		return;
	}
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicGifId );
	if ( pPicObjTmp->GetType() != PICOBJTYPE_GIF ) {
		assert( FALSE );
		return;
	}
	pPicGifObj = (PicGifObject*)pPicObjTmp;

	//
	assert( m_containerSLInfo.size() == 1 );
	if ( !_GetRect( pEditorLayoutEngine, m_containerSLInfo[0], rcInCanvas ) )
		return;
	assert( m_uLength == ( rcInCanvas.right - rcInCanvas.left ) );
	assert( m_uHeight == ( rcInCanvas.bottom - rcInCanvas.top ) );
	pEditorCanvas->FillRect( rcInCanvas, pEditorCanvas->GetBkColor(), FALSE );
	pPicGifObj->SetCurFrameIndex( m_uFrameIndexCur );
	pEditorCanvas->DrawImage( pPicGifObj->GetImage(), rcInCanvas, m_bSelected ? FALSE : bUpdate2View );
	
	if ( m_bSelected ) {
		pEditorCanvas->InvertRect( rcInCanvas, bUpdate2View );
	}
	
}

//void CStuffObjPicGif::Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View ) {
//	if ( !pEditorRoot || !pEditorCanvas ) {
//		assert( FALSE );
//		return;
//	}
//	if ( !m_hMemBitmap )
//		return; // 
//	RECT rcInCanvas;
//	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
//	
//	pEditorLayoutEngine = pEditorRoot->m_pEditorLayoutEngine;
//	//
//	assert( m_containerSLInfo.size() == 1 );
//	if ( !_GetRect( pEditorLayoutEngine, m_containerSLInfo[0], rcInCanvas ) )
//		return;
//
//	assert( m_uLength == ( rcInCanvas.right - rcInCanvas.left ) );
//	assert( m_uHeight == ( rcInCanvas.bottom - rcInCanvas.top ) );
//	//pEditorCanvas->BitBlt( rcInCanvas, m_hMemDC, 0, 0, bUpdate2View );
//	pEditorCanvas->StretchBlt( rcInCanvas, m_hMemDC, 0, 0, m_sizeMemBitmapRaw.cx, m_sizeMemBitmapRaw.cy, bUpdate2View );
//	
//	if ( m_bSelected ) {
//		pEditorCanvas->InvertRect( rcInCanvas, bUpdate2View );
//	}
//}

void CStuffObjPicGif::_DeleteLocationMetaData( void* pMetaData ) {
	// do nothing.
	return;
}

BOOL CStuffObjPicGif::_CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData ) {
	if ( m_uPicGifId == TSPICOBJID_INVALID )
		return FALSE;
	SIZE sizeDisplay;

	sizeDisplay = _GetDisplayPicSize();
	//
	if ( sizeDisplay.cx <= uSpaceOffer ) {
		uSpaceEat = sizeDisplay.cx;
		m_uLength = sizeDisplay.cx;
		m_uHeight = sizeDisplay.cy;
	} else {
		uSpaceEat = uSpaceOffer;
		m_uLength = uSpaceOffer;
		m_uHeight = sizeDisplay.cy * m_uLength / sizeDisplay.cx;
	}
	return TRUE;
}

void CStuffObjPicGif::_MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged ) {
	unsigned int uStuffObjIndexCur;
	unsigned int uStuffObjIndexBegin;
	unsigned int uStuffObjIndexEnd;

	// get uStuffObjIndexCur
	if ( !pEditorRoot->m_pEditorData->GetStuffObjIndex( m_idStuffObj, uStuffObjIndexCur ) ) {
		assert( FALSE );
		return;
	}
	// get uStuffObjIndexBegin
	if ( !pPosObjForward->HitTest( uStuffObjIndexBegin, pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	// get uStuffObjIndexEnd
	if ( !pPosObjBackward->HitTest( uStuffObjIndexEnd, pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	assert( ( uStuffObjIndexCur >= uStuffObjIndexBegin )
		&& ( uStuffObjIndexCur <= uStuffObjIndexEnd ) );
	//
	if ( uStuffObjIndexCur < uStuffObjIndexBegin || uStuffObjIndexCur > uStuffObjIndexEnd ) {
		_ClearPickDistrict();
		return;
	} 

	if ( m_bSelected ) {
		bStateChanged = FALSE;
	} else {
		bStateChanged = TRUE;
	}
	//
	m_bSelected = TRUE;
}

void CStuffObjPicGif::_SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot ) {

}

void CStuffObjPicGif::_SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return;
	}
	if ( uZoomScale == m_uZoomScaleCur )
		return;
	//
	m_uZoomScaleCur = uZoomScale;
}

void CStuffObjPicGif::_ClearPickDistrict() {
	m_bSelected = FALSE;
}

void CStuffObjPicGif::_ReleaseSpace() {
	::StuffObjBase::_ReleaseSpace();
	m_uLength = 0;
	m_uHeight = 0;
}

HCURSOR CStuffObjPicGif::_GetHCursor() {
	return ::LoadCursor( NULL, IDC_ARROW );
}

BOOL CStuffObjPicGif::_IsNeedMoreSpace( unsigned int& uSpaceNeed ) {
	SIZE sizeDisplay;

	sizeDisplay = _GetDisplayPicSize();
	if ( m_uLength == 0 ) {
		uSpaceNeed = sizeDisplay.cx;
		return TRUE;
	}
	
	assert( m_uLength <= sizeDisplay.cx );
	return FALSE;
}


SIZE CStuffObjPicGif::_GetDisplayPicSize() {
	SIZE sizeDisplay;
	PicObjBase* pPicObjTmp = NULL;
	PicGifObject* pPicObjGif = NULL;

	sizeDisplay.cx = 1;
	sizeDisplay.cy = 1;
	//
	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicGifId, &pPicObjTmp ) ) {
		assert( FALSE );
		return sizeDisplay;
	}
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicGifId );
	if ( !pPicObjTmp || !pPicObjTmp->IsValid() || pPicObjTmp->GetType() != PICOBJTYPE_GIF ) {
		assert( FALSE );
		return sizeDisplay;
	}
	pPicObjGif = (PicGifObject*)pPicObjTmp;
	//
	sizeDisplay.cx = max(1, pPicObjGif->GetSize().cx * m_uZoomScaleCur / ZOOMSCALE_RAW);
	sizeDisplay.cy = max(1, pPicObjGif->GetSize().cy * m_uZoomScaleCur / ZOOMSCALE_RAW);
	// the display cap: shrink proportionally to fit, never upscale
	if ( ( sizeDisplay.cx > STUFFOBJ_PIC_MAX_DISPLAY_WIDTH ) || ( sizeDisplay.cy > STUFFOBJ_PIC_MAX_DISPLAY_HEIGHT ) ) {
		if ( STUFFOBJ_PIC_MAX_DISPLAY_WIDTH * sizeDisplay.cy < STUFFOBJ_PIC_MAX_DISPLAY_HEIGHT * sizeDisplay.cx ) {
			// width is the binding side
			sizeDisplay.cy = sizeDisplay.cy * STUFFOBJ_PIC_MAX_DISPLAY_WIDTH / sizeDisplay.cx;
			sizeDisplay.cx = STUFFOBJ_PIC_MAX_DISPLAY_WIDTH;
		} else {
			// height is the binding side
			sizeDisplay.cx = sizeDisplay.cx * STUFFOBJ_PIC_MAX_DISPLAY_HEIGHT / sizeDisplay.cy;
			sizeDisplay.cy = STUFFOBJ_PIC_MAX_DISPLAY_HEIGHT;
		}
	}
	//
	return sizeDisplay;
}

BOOL CStuffObjPicGif::GetRectInWnd( HMEditorRoot* pEditorRoot, RECT& rcInWnd ) {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
	RECT rcInCanvas;
	
	pEditorLayoutEngine = pEditorRoot->m_pEditorLayoutEngine;
	if ( m_containerSLInfo.size() != 1 ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !_GetRect( pEditorLayoutEngine, m_containerSLInfo[0], rcInCanvas ) )
		return FALSE;
	//
	return pEditorRoot->m_pEditorView->GetCanvas()->RectCanvas2Wnd( rcInCanvas, rcInWnd );
}