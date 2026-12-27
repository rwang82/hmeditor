#include "stdafx.h"
#include "StuffObjPicGdiplus.h"
#include "PicObjDepositoryTS.h"
#include "PicObjGdiplus.h"
#include "HMEditorRoot.h"
#include "HMEditorCanvas.h"
#include "HMEditorData.h"
#include "PositionObj.h"
#include "DataExportJson.h"
#include "MemFuncPack.h"
#include "FuncPack.h"
#include <assert.h>

CStuffObjPicGdiplus::CStuffObjPicGdiplus( const string_type& strFilePath, unsigned int uZoomScale )
: m_uPicObjId( TSPICOBJID_INVALID )
, m_uLength( 0 )
, m_uHeight( 0 )
, m_bSelected( FALSE )
, m_uZoomScaleCur( uZoomScale ) {
	unsigned int uPicObjIdTmp = 0;
	// every bail-out below leaves the object "invalid" (see IsValid); the raw
	// size must not be garbage on those paths
	memset( &m_sizeRawPic, 0, sizeof( SIZE ) );
	//
	if ( !TSPICOBJDEPOSITORY_INSTANCE->CreatePicObj( strFilePath, uPicObjIdTmp ) )
		return;
	m_uPicObjId = uPicObjIdTmp;
	//
	_Init();
}

BOOL CStuffObjPicGdiplus::IsValid() const {
	// the same test _Init applies: the picture object is there, it loaded, and
	// it is a GDI+ image (a GIF path routed here yields a valid object of the
	// wrong type, which _Init rejects and the layout cannot draw)
	if ( m_uPicObjId == TSPICOBJID_INVALID )
		return FALSE;
	PicObjBase* pPicObj = NULL;
	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicObjId, &pPicObj ) )
		return FALSE;
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicObjId );
	if ( !pPicObj || !pPicObj->IsValid() || ( pPicObj->GetType() != PICOBJTYPE_GDIPLUS ) )
		return FALSE;
	return TRUE;
}

CStuffObjPicGdiplus::~CStuffObjPicGdiplus() {
	TSPICOBJDEPOSITORY_INSTANCE->DestroyPicObj( m_uPicObjId );
}

unsigned int CStuffObjPicGdiplus::GetHeight() {
	return m_uHeight;
}

unsigned int CStuffObjPicGdiplus::GetLength() {
	SIZE sizeDisplay;

	sizeDisplay = _GetDisplayPicSize();
	//assert( m_uLength <= m_sizeRawPic.cx );
	assert( m_uLength <= sizeDisplay.cx );
	return m_uLength;
}

BOOL CStuffObjPicGdiplus::CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObjBegin || !pPosObjEnd || !pEditorRoot || !ppStuffObjClone ) {
		assert( FALSE );
		return FALSE;
	}
	Json::Value nodeImage;
	Json::Value nodeData;
	PicObjBase* pPicObj = NULL;
	string_type strPicFilePath;

	if ( !IsInRange( pPosObjBegin, pPosObjEnd, pEditorRoot ) )
		return FALSE;

	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicObjId, &pPicObj ) )
		return FALSE;
	strPicFilePath = pPicObj->GetFilePath();
	TSPICOBJDEPOSITORY_INSTANCE->ReleasePicObj( m_uPicObjId );

	*ppStuffObjClone = new CStuffObjPicGdiplus( strPicFilePath, m_uZoomScaleCur );
	return TRUE;
}

void CStuffObjPicGdiplus::Accept( CDataExportJson* pDataExport ) const {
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
	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicObjId, &pPicObj ) )
		return;
	sizePic = pPicObj->GetSize();
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicObjId );
	FillTStringToJsonNode( nodePicFilePath, pPicObj->GetFilePath() );
	nodeData[ "filepath" ] = nodePicFilePath;
	nodeData[ "rawwidth" ] = sizePic.cx;
	nodeData[ "rawheight" ] = sizePic.cy;
	nodeImage["type"] = "image";
	nodeImage["data"] = nodeData;
	//
	Json::Value& aryDatas = pDataExport->GetDatasNode();
	aryDatas.append( nodeImage );
}

void CStuffObjPicGdiplus::Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View ) {
	if ( !pEditorRoot || !pEditorCanvas ) {
		assert( FALSE );
		return;
	}
	if ( m_uPicObjId == TSPICOBJID_INVALID )
		return;
	PicObjBase* pPicObjTmp = NULL;
	PicGdipObject* pPicGdipObj = NULL;
	RECT rcInCanvas;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
	
	// get pPicGdipObj.
	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicObjId, &pPicObjTmp ) ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicObjId );
	if ( !pPicObjTmp || !pPicObjTmp->IsValid() || ( pPicObjTmp->GetType() != PICOBJTYPE_GDIPLUS ) ) {
		assert( FALSE );
	}
	pPicGdipObj = (PicGdipObject*)pPicObjTmp;
	// get rcInCanvas
	pEditorLayoutEngine = pEditorRoot->m_pEditorLayoutEngine;
	assert( m_containerSLInfo.size() == 1 );
	if ( !_GetRect( pEditorLayoutEngine, m_containerSLInfo[0], rcInCanvas ) )
		return;
	
	//
	pEditorCanvas->DrawImage( pPicGdipObj->GetImage(), rcInCanvas, bUpdate2View );
	
	//
	if ( m_bSelected ) {
		pEditorCanvas->InvertRect( rcInCanvas, bUpdate2View );
	}
}

void CStuffObjPicGdiplus::_DeleteLocationMetaData( void* pMetaData ) {
	// do nothing.
	return;
}

BOOL CStuffObjPicGdiplus::_CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData ) {
	if ( m_uPicObjId == TSPICOBJID_INVALID )
		return FALSE;
	SIZE sizeDisplay;

	sizeDisplay = _GetDisplayPicSize();
	//
	//if ( m_sizeRawPic.cx <= uSpaceOffer ) {
	if ( sizeDisplay.cx <= uSpaceOffer ) {
		//uSpaceEat = m_sizeRawPic.cx;
		//m_uLength = m_sizeRawPic.cx;
		//m_uHeight = m_sizeRawPic.cy;

		uSpaceEat = sizeDisplay.cx;
		m_uLength = sizeDisplay.cx;
		m_uHeight = sizeDisplay.cy;
	} else {
		uSpaceEat = uSpaceOffer;
		m_uLength = uSpaceOffer;
		//m_uHeight = m_sizeRawPic.cy * m_uLength / m_sizeRawPic.cx;
		m_uHeight = sizeDisplay.cy * m_uLength / sizeDisplay.cx;
	}
	return TRUE;
}

void CStuffObjPicGdiplus::_MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged ) {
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

void CStuffObjPicGdiplus::_ReleaseSpace() {
	::StuffObjBase::_ReleaseSpace();
	m_uLength = 0;
	m_uHeight = 0;
}

HCURSOR CStuffObjPicGdiplus::_GetHCursor() {
	return ::LoadCursor( NULL, IDC_ARROW );
}

BOOL CStuffObjPicGdiplus::_IsNeedMoreSpace( unsigned int& uSpaceNeed ) {	
	SIZE sizePicSizeZoomScale;

	sizePicSizeZoomScale = _GetDisplayPicSize();
	if ( m_uLength == 0 ) {
		uSpaceNeed = sizePicSizeZoomScale.cx;
		return TRUE;
	}
	
	//assert( m_uLength <= m_sizeRawPic.cx );
	assert( m_uLength <= sizePicSizeZoomScale.cx );
	return FALSE;
}

void CStuffObjPicGdiplus::_ClearPickDistrict() {
	m_bSelected = FALSE;
}

SIZE CStuffObjPicGdiplus::_GetDisplayPicSize() {
	SIZE sizeDisplay;

	// an object whose picture did not load is 1x1, never 0x0: the layout
	// divides by the display width (same default as CStuffObjPicGif)
	sizeDisplay.cx = 1;
	sizeDisplay.cy = 1;
	if ( ( m_uPicObjId == TSPICOBJID_INVALID ) || ( m_sizeRawPic.cx == 0 ) || ( m_sizeRawPic.cy == 0 ) )
		return sizeDisplay;
	//
	sizeDisplay.cx = m_sizeRawPic.cx*m_uZoomScaleCur/ZOOMSCALE_RAW;
	sizeDisplay.cy = m_sizeRawPic.cy*m_uZoomScaleCur/ZOOMSCALE_RAW;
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
	return sizeDisplay;
}

void CStuffObjPicGdiplus::_SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot ) {

}

void CStuffObjPicGdiplus::_SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot ) {
	if ( uZoomScale == m_uZoomScaleCur )
		return;
	m_uZoomScaleCur = uZoomScale;

}

void CStuffObjPicGdiplus::_Init() {
	if ( m_uPicObjId == TSPICOBJID_INVALID )
		return;
	PicObjBase* pPicObjTmp = NULL;
	PicGdipObject* pPicObjGdiplus = NULL;
	
	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicObjId, &pPicObjTmp ) ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicObjId );
	if ( !pPicObjTmp || !pPicObjTmp->IsValid() || pPicObjTmp->GetType() != PICOBJTYPE_GDIPLUS ) {
		assert( FALSE );
		return;
	}
	pPicObjGdiplus = (PicGdipObject*)pPicObjTmp;
	// get m_sizeRawPic
	m_sizeRawPic = pPicObjGdiplus->GetSize();
}

BOOL CStuffObjPicGdiplus::GetPicFilePath( std::basic_string< TCHAR >& tstrImageFilePath ) {
	PicObjBase* pPicObjBase = NULL;

	if ( !TSPICOBJDEPOSITORY_INSTANCE->GetPicObj( m_uPicObjId, &pPicObjBase ) ) {
		return FALSE;
	}
	CMemFuncPack mfpkReleasePicObj( TSPICOBJDEPOSITORY_INSTANCE, &CPicObjDepositoryTS::ReleasePicObj, m_uPicObjId );
	//
	tstrImageFilePath = pPicObjBase->GetFilePath();
	return TRUE;
}
