#include "stdafx.h"
#include "StuffObjTab.h"
#include "HMEditorMisc.h"
#include "HMEditorCanvas.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorData.h"
#include "HMEditorCfgParam.h"
#include "PositionObj.h"
#include "DataExportJson.h"
#include "FontDepository.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include "StuffObjAttributeBase.h"
#include "StuffObjAttriFont.h"
#include <assert.h>

#define TABSTOP_COUNT (4)

CStuffObjTab::CStuffObjTab( unsigned int uFontId, HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale )
: m_uFontId( uFontId )
, m_uRawLength( 0 )
, m_uLength( 0 )
, m_bSelected( FALSE )
, m_uZoomScaleCur( uZoomScale ) {
	assert( FONTDEPOSITORY_INSTANCE->HasFont( m_uFontId ) );
	FONTDEPOSITORY_INSTANCE->AddFontRef( m_uFontId );
	
	_UpdateLength( pEditorCanvas );
}

CStuffObjTab::~CStuffObjTab() {

	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( m_uFontId );
}

unsigned int CStuffObjTab::GetHeight() {
	const FontObject* pFontObj = NULL;
	LOGFONT lFont;
	unsigned int uCellHeight;

	// calculate uCellHeight;
	pFontObj = FONTDEPOSITORY_INSTANCE->GetFontObj( m_uFontId );
	CMemFuncPack mfpkReleaseFont( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, m_uFontId );
	assert( pFontObj );
	if ( !pFontObj )
		return 0;
	pFontObj->GetLOGFONT( lFont );
	if ( lFont.lfHeight > 0 )
		uCellHeight = lFont.lfHeight;
	else {
		unsigned int uLeadHeight;

		if ( !GetInternalAndExternalLeadingOfLogFont( lFont, uLeadHeight ) ) {
			assert( FALSE );
			uLeadHeight = 0;
		}
		uCellHeight = ( -lFont.lfHeight + uLeadHeight );
	}

	return uCellHeight*m_uZoomScaleCur/ZOOMSCALE_RAW;
}

BOOL CStuffObjTab::_CreateZoomScaledFontId( unsigned int uFontIdOrigin, unsigned int& uFontIdZoomScale ) {
	if ( !FONTDEPOSITORY_INSTANCE->HasFont( uFontIdOrigin ) )
		return FALSE;
	const FontObject* pFontObj = NULL;
	LOGFONT lFont;

	// 
	pFontObj = FONTDEPOSITORY_INSTANCE->GetFontObj( uFontIdOrigin );
	CMemFuncPack mfpkReleaseFont( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdOrigin );
	pFontObj->GetLOGFONT( lFont );
	lFont.lfHeight = (int)lFont.lfHeight * (int)m_uZoomScaleCur / (int)ZOOMSCALE_RAW;
	//
	uFontIdZoomScale = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	return TRUE;
}

void CStuffObjTab::_UpdateLength( HMEditorCanvas* pEditorCanvas ) {
	if ( !pEditorCanvas )
		return;
	const FontObject* pFontObj = NULL;
	HFONT hFontOld = NULL;
	RECT rcCalc;
	unsigned int uCellHeight;
	unsigned int uFontIdZoomScale;
	
	// get uFontIdZoomScale
	if ( !_CreateZoomScaledFontId( m_uFontId, uFontIdZoomScale ) ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkReleaseFontId( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdZoomScale );
	// get pFontObj
	pFontObj = FONTDEPOSITORY_INSTANCE->GetFontObj( uFontIdZoomScale );
	CMemFuncPack mfpkReleaseFont( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdZoomScale );
	//
	uCellHeight = GetHeight();
	::SetRect( &rcCalc, 0, 0, 5, uCellHeight );	
	pEditorCanvas->DrawText( _T(" "), 1, &rcCalc, DT_CALCRECT|DT_BOTTOM|DT_SINGLELINE|DT_NOPREFIX, FALSE );
	//
	m_uRawLength = ( rcCalc.right - rcCalc.left ) * TABSTOP_COUNT * m_uZoomScaleCur / ZOOMSCALE_RAW;
	m_uLength = m_uRawLength;
}

unsigned int CStuffObjTab::GetLength() {
	return m_uLength;
}

void CStuffObjTab::Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View ) {
	if ( !pEditorRoot || !pEditorCanvas ) {
		assert( FALSE );
		return;
	}
	RECT rcInCanvas;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;

	// get rcInCanvas
	pEditorLayoutEngine = pEditorRoot->m_pEditorLayoutEngine;
	assert( m_containerSLInfo.size() == 1 );
	if ( !_GetRect( pEditorLayoutEngine, m_containerSLInfo[0], rcInCanvas ) )
		return;
	//
	if ( m_bSelected ) {
		pEditorCanvas->FillRect( rcInCanvas, pEditorRoot->m_pEditorCfgParam->GetClrTxtSelBk(), bUpdate2View );
	} else {
		pEditorCanvas->FillRect( rcInCanvas, pEditorCanvas->GetBkColor(), bUpdate2View );
	}
}

BOOL CStuffObjTab::CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObjBegin || !pPosObjEnd || !pEditorRoot || !ppStuffObjClone ) {
		assert( FALSE );
		return FALSE;
	}

	if ( !IsInRange( pPosObjBegin, pPosObjEnd, pEditorRoot ) )
		return FALSE;

	*ppStuffObjClone = new CStuffObjTab( m_uFontId, pEditorRoot->m_pEditorView->GetCanvas(), m_uZoomScaleCur );
	return TRUE;
}

void CStuffObjTab::Accept( CDataExportJson* pDataExport ) const {
	if ( !pDataExport || !pDataExport->m_pPosObjForward || !pDataExport->m_pPosObjBackward ) {
		assert( FALSE );
		return;
	}
	Json::Value nodeTab;
	Json::Value nodeData;
	unsigned int uFontIndex;
	LOGFONT lFont;
	const FontObject* pFontObj = NULL;
	
	if ( !IsInRange( pDataExport->m_pPosObjForward, pDataExport->m_pPosObjBackward, pDataExport->m_pEditorRoot ) )
		return;
	//
	// font
	pFontObj = FONTDEPOSITORY_INSTANCE->GetFontObj( m_uFontId );
	if ( !pFontObj ) {
		assert( FALSE );
		return;
	}
	pFontObj->GetLOGFONT( lFont );
	pDataExport->pushbackFont( lFont, uFontIndex );
	nodeData[ "font" ] = uFontIndex;
	nodeTab["data"] = nodeData;
	nodeTab["type"] = "tab";
	
	//
	Json::Value& aryDatas = pDataExport->GetDatasNode();
	aryDatas.append( nodeTab );
}

void CStuffObjTab::_SetFontId( unsigned int uFontIdNew, HMEditorRoot* pEditorRoot ) {
	if ( ( m_uFontId == uFontIdNew ) || !pEditorRoot )
		return;
	FONTDEPOSITORY_INSTANCE->AddFontRef( uFontIdNew );
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( m_uFontId );
	//
	m_uFontId = uFontIdNew;
	//
	_UpdateLength( pEditorRoot->m_pEditorView->GetCanvas() );
}

void CStuffObjTab::_DeleteLocationMetaData( void* pMetaData ) {
	// do nothing.
	return;
}

BOOL CStuffObjTab::_CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData ) {
	//
	if ( m_uRawLength <= uSpaceOffer ) {
		uSpaceEat = m_uRawLength;
		m_uLength = m_uRawLength;
	} else {
		uSpaceEat = uSpaceOffer;
		m_uLength = uSpaceOffer;
	}
	return TRUE;
}

void CStuffObjTab::_MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged ) {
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

void CStuffObjTab::_ClearPickDistrict() {
	m_bSelected = FALSE;
}

void CStuffObjTab::_SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return;
	}
	if ( uZoomScale == m_uZoomScaleCur )
		return;
	//
	m_uZoomScaleCur = uZoomScale;
	//
	_UpdateLength( pEditorRoot->m_pEditorView->GetCanvas() );
}


BOOL CStuffObjTab::_IsNeedNewCanvasLine( unsigned int uCurPosStart, unsigned int uSpaceOffer, unsigned int uSpaceNeed ) {
	if ( uSpaceOffer == 0 )
		return TRUE;
	return FALSE;
}

void CStuffObjTab::_SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot ) {
	if ( !pStuffObjAttribute || !pEditorRoot )
		return;
	switch ( pStuffObjAttribute->GetType() )
	{
	case STUFFOBJATTRIBUTETYPE_FONT:
		{
			StuffObjAttriFont* pStuffObjAttriFont = NULL;

			pStuffObjAttriFont = (StuffObjAttriFont*)pStuffObjAttribute;
			_SetFontId( pStuffObjAttriFont->GetFontId(), pEditorRoot );
		}
		break;
	default:
		break;
	}
}
