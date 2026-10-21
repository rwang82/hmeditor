#include "stdafx.h"
#include "StuffLayoutEngine.h"
#include "HMEditorData.h"
#include "HMEditorCanvas.h"
#include "StuffObjBase.h"

CanvasLineInfo::CanvasLineInfo() 
: m_uHeight( 0 )
, m_uEndPosition( 0 ) {
}
CanvasLineInfo::~CanvasLineInfo() {
}

StuffLayoutEngine::StuffLayoutEngine()
: m_uCanvasWidth( 0 ) {
	_Reset();
}

StuffLayoutEngine::~StuffLayoutEngine() {
	_Clear();
}

BOOL StuffLayoutEngine::CalcNewStuffObjPosition( HMEditorData* pEditorData, StuffObjBase* pStuffObj ) {
	if ( !pEditorData || !pStuffObj )
		return FALSE;

	return _CalcNewStuffObjPosition( pEditorData, pStuffObj );
}

BOOL StuffLayoutEngine::_CalcNewStuffObjPosition( HMEditorData* pEditorData, StuffObjBase* pStuffObj ) {
	if ( !pEditorData || !pStuffObj )
		return FALSE;
	//
	pStuffObj->ReleaseSpace();
	// check if pStuffObj need whole line
	if ( pStuffObj->IsNeedWholeLine() ) {
		return _FillWholeLineStuff( pEditorData, pStuffObj );
	} else {
		
	}
	
	return FALSE;
}

BOOL StuffLayoutEngine::_FillWholeLineStuff( HMEditorData* pEditorData, StuffObjBase* pStuffObj ) {
	if ( !pEditorData || !pStuffObj )
		return FALSE;
	CanvasLineInfo* pCanvasLineInfo = NULL;	
	RECT rcLoacation;
	unsigned int uLineTopPos;
	unsigned int uLineIndex;
	//
	pCanvasLineInfo = _GetEndLineInfo();
	if ( !pCanvasLineInfo ) 
		return FALSE;
	if ( pCanvasLineInfo->m_uEndPosition != 0 || ( pCanvasLineInfo->m_containerStuffObjId.size() != 0 ) ) {
		pCanvasLineInfo = _PushBackNewLine();
	}
	//
	if ( !_GetLineTopPositon( pCanvasLineInfo, uLineTopPos ) )
		return FALSE;
	if ( !_LineInfo2LineIndex( pCanvasLineInfo, uLineIndex ) )
		return FALSE;
	// 
	rcLoacation.left = 0;
	rcLoacation.right = m_uCanvasWidth;
	rcLoacation.top = uLineTopPos;
	rcLoacation.bottom = uLineTopPos + pStuffObj->GetHeight();
	//
	if ( !pStuffObj->EatSpace( uLineIndex, rcLoacation ) ) 
		return FALSE;
	//
	pCanvasLineInfo->m_uEndPosition = m_uCanvasWidth;
	pCanvasLineInfo->m_uHeight = pStuffObj->GetHeight();
	pCanvasLineInfo->m_containerStuffObjId.push_back( pStuffObj->GetId() );
	return TRUE;
}

BOOL StuffLayoutEngine::UpdateAllStuffObjPosition( HMEditorData* pEditorData, HMEditorCanvas* pEditorCanvas, unsigned int uNewCanvasWidth ) {
	if ( m_uCanvasWidth == uNewCanvasWidth ) return TRUE;
	if ( !pEditorData ) return FALSE;
	unsigned int uIndexStuff, uCountStuff;
	StuffObjBase* pStuffObj = NULL;
	//
	_Reset();
	//
	uCountStuff = pEditorData->GetStuffObjCount();
	for ( uIndexStuff = 0; uIndexStuff<uCountStuff; ++uIndexStuff ) {
		pStuffObj = pEditorData->GetStuffObj( uIndexStuff );
		_CalcNewStuffObjPosition( pEditorData, pStuffObj );
	}
	
	// it's debug code.
	SIZE oldSize = pEditorCanvas->m_sizeCanvas;
	pEditorCanvas->m_sizeCanvas.cx = max( pEditorCanvas->m_sizeCanvas.cx, uNewCanvasWidth );
	if ( pEditorCanvas->m_sizeCanvas.cx > oldSize.cx )
		pEditorCanvas->_UpdateMemBitmap( pEditorCanvas->m_sizeCanvas );

	
	return TRUE;
}


BOOL StuffLayoutEngine::_GetLineTopPositon( unsigned int uIndexLine, unsigned int& uLineTopPos ) const {
	if ( uIndexLine >= m_containerCanvasLineInfo.size() ) 
		return FALSE;
	unsigned int uHeightSum = 0;
	canvaslineinfo_container_type::const_iterator c_itInfo, c_iendInfo;
	
	uHeightSum = 0;
	c_iendInfo = m_containerCanvasLineInfo.end();
	for ( c_itInfo = m_containerCanvasLineInfo.begin(); c_itInfo<c_iendInfo; ++c_itInfo ) {
		if ( uIndexLine == 0 ) {
			uLineTopPos = uHeightSum;
			return TRUE;
		} 
		--uIndexLine;
		uHeightSum += (*c_itInfo)->m_uHeight;
	}

	return FALSE;
}

BOOL StuffLayoutEngine::_GetLineTopPositon( const CanvasLineInfo* pLineInfo, unsigned int& uLineTopPos ) const {
	if ( !pLineInfo ) 
		return FALSE;
	unsigned int uHeightSum = 0;
	canvaslineinfo_container_type::const_iterator c_itInfo, c_iendInfo;

	uHeightSum = 0;
	c_iendInfo = m_containerCanvasLineInfo.end();
	for ( c_itInfo = m_containerCanvasLineInfo.begin(); c_itInfo<c_iendInfo; ++c_itInfo ) {
		if ( pLineInfo == (*c_itInfo) ) {
			uLineTopPos = uHeightSum;
			return TRUE;
		} 
		uHeightSum += (*c_itInfo)->m_uHeight;
	}

	return FALSE;
}

BOOL StuffLayoutEngine::_LineInfo2LineIndex( const CanvasLineInfo* pLineInfo, unsigned int& uLineIndex ) const {
	canvaslineinfo_container_type::const_iterator c_itLineInfo, c_iendLineInfo;
	unsigned int uIndex;

	uIndex = 0;
	c_iendLineInfo = m_containerCanvasLineInfo.end();
	for ( c_itLineInfo = m_containerCanvasLineInfo.begin(); c_itLineInfo<c_iendLineInfo; ++c_itLineInfo ) {
		if ( (*c_itLineInfo) == pLineInfo ) {
			uLineIndex = uIndex;
			return TRUE;
		}
		++uIndex;
	}

	return FALSE;
}

void StuffLayoutEngine::_Reset() {
	CanvasLineInfo* pCanvasLineInfo = NULL;
	//
	_Clear();
	//
	_PushBackNewLine();
	//
	m_uCanvasWidth = 0;
}

void StuffLayoutEngine::_Clear() {
	canvaslineinfo_container_type::iterator itInfo, iendInfo;
	CanvasLineInfo* pCanvasLineInfo = NULL;

	//
	iendInfo = m_containerCanvasLineInfo.end();
	for ( itInfo = m_containerCanvasLineInfo.begin(); itInfo!=iendInfo; ++itInfo ) {
		pCanvasLineInfo = (*itInfo);
		delete pCanvasLineInfo;
		pCanvasLineInfo = NULL;
	}
	m_containerCanvasLineInfo.clear();
}

CanvasLineInfo* StuffLayoutEngine::_GetEndLineInfo() {
	if ( m_containerCanvasLineInfo.size() ) return NULL;

	return *( m_containerCanvasLineInfo.begin() + ( m_containerCanvasLineInfo.size() - 1 ) );
}

CanvasLineInfo* StuffLayoutEngine::_PushBackNewLine() {
	CanvasLineInfo* pCanvasLineInfo = NULL;

	pCanvasLineInfo = new CanvasLineInfo();
	pCanvasLineInfo->m_uHeight = 0;
	pCanvasLineInfo->m_uEndPosition = 0;
	m_containerCanvasLineInfo.push_back( pCanvasLineInfo );
	return pCanvasLineInfo;
}