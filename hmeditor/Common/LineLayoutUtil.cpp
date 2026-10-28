#include "stdafx.h"
#include "LineLayoutUtil.h"
#include "StuffObjBase.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorCfgParam.h"
#include "HMEditorMisc.h"

BOOL LineLayoutUtil::CalcStuffObjPosition( StuffObjBase* pStuffObj, HMEditorRoot* pEditorRoot, unsigned int uLayoutWidth, unsigned int uZoomScale, line_container_type& containerLines ) {
	if ( !pStuffObj || ( uLayoutWidth == 0 ) )
		return FALSE;
	CanvasLineInfo* pCanvasLineInfo = NULL;
	unsigned int uLineIndex;
	unsigned int uPosStart;
	unsigned int uSpaceOffer;
	unsigned int uSpaceEat;
	unsigned int uSpaceNeed;

	//
	pCanvasLineInfo = GetEndLineInfo( containerLines );
	if ( !pCanvasLineInfo )
		return FALSE;
	//
	if ( !LineInfo2LineIndex( containerLines, pCanvasLineInfo, uLineIndex ) )
		return FALSE;
	// layout stuff object.
	pStuffObj->_ReleaseSpace();
	pStuffObj->_SetZoomScale( uZoomScale, pEditorRoot );
	while ( pStuffObj->_IsNeedMoreSpace( uSpaceNeed ) ) {
		uPosStart = pCanvasLineInfo->m_uEndPosition;
		uSpaceOffer = ( uLayoutWidth <= uPosStart ) ? 0 : (uLayoutWidth - uPosStart);
		//if ( ( uSpaceNeed > uSpaceOffer ) && ( uPosStart != 0 ) ) {
		if ( pStuffObj->_IsNeedNewCanvasLine( uPosStart, uSpaceOffer, uSpaceNeed ) ) {
			pCanvasLineInfo = PushBackNewLine( pEditorRoot, containerLines );
			uPosStart = pCanvasLineInfo->m_uEndPosition;
			uSpaceOffer = uLayoutWidth - uPosStart;
			++uLineIndex;
		}
		// stuff object eat space.
		if ( !pStuffObj->_EatSpace( uLineIndex, uPosStart, uSpaceOffer, uSpaceEat ) )
			return FALSE;
		//assert( uSpaceEat <= uSpaceOffer );
		//if ( uSpaceEat > uSpaceOffer )
		//	return FALSE;
		//
		pCanvasLineInfo->m_uEndPosition += uSpaceEat;
		pCanvasLineInfo->m_uHeight = max ( pStuffObj->GetHeight(), pCanvasLineInfo->m_uHeight );
		pCanvasLineInfo->m_containerStuffObjId.push_back( pStuffObj->GetId() );
	}

	if ( pCanvasLineInfo->m_containerStuffObjId.size() == 1 ) {
		pCanvasLineInfo->m_uHeight = pStuffObj->GetHeight();
	}

	return TRUE;
}

CanvasLineInfo* LineLayoutUtil::GetEndLineInfo( line_container_type& containerLines ) {
	if ( containerLines.size() == 0 ) return NULL;
	return *( containerLines.rbegin() );
}

unsigned int LineLayoutUtil::GetLineCount( const line_container_type& containerLines ) {
	return (unsigned int)containerLines.size();
}

CanvasLineInfo* LineLayoutUtil::GetLineInfo( const line_container_type& containerLines, unsigned int uIndexLine ) {
	if ( uIndexLine >= containerLines.size() )
		return NULL;
	return containerLines[ uIndexLine ];
}

BOOL LineLayoutUtil::GetLineTopPositon( const line_container_type& containerLines, unsigned int uIndexLine, unsigned int& uLineTopPos ) {
	if ( uIndexLine >= containerLines.size() )
		return FALSE;
	uLineTopPos = containerLines[ uIndexLine ]->m_uCLTopPos;
	return TRUE;
}

BOOL LineLayoutUtil::LineInfo2LineIndex( const line_container_type& containerLines, const CanvasLineInfo* pLineInfo, unsigned int& uLineIndex ) {
	line_container_type::const_iterator c_itLineInfo, c_iendLineInfo;
	unsigned int uIndex;

	uIndex = 0;
	c_iendLineInfo = containerLines.end();
	for ( c_itLineInfo = containerLines.begin(); c_itLineInfo<c_iendLineInfo; ++c_itLineInfo ) {
		if ( (*c_itLineInfo) == pLineInfo ) {
			uLineIndex = uIndex;
			return TRUE;
		}
		++uIndex;
	}

	return FALSE;
}

unsigned int LineLayoutUtil::GetTotalHeight( const line_container_type& containerLines ) {
	if ( containerLines.size() == 0 )
		return 0;
	return containerLines[ containerLines.size() - 1 ]->m_uCLTopPos + containerLines[ containerLines.size() - 1 ]->m_uHeight;
}

CanvasLineInfo* LineLayoutUtil::PushBackNewLine( HMEditorRoot* pEditorRoot, line_container_type& containerLines ) {
	CanvasLineInfo* pCanvasLineInfoLast = NULL;
	CanvasLineInfo* pCanvasLineInfoNew = NULL;
	unsigned int uCLTopPos;
	unsigned int uEmptyLineHeight;

	// check last line height.
	if ( containerLines.size() != 0 ) {
		pCanvasLineInfoLast = containerLines[ containerLines.size() - 1 ];
		if ( pCanvasLineInfoLast->m_uHeight == 0 ) {
			// an empty line closes at the canvas font cell height - asked
			// for only when it happens, the metric is not free
			uEmptyLineHeight = GetCanvasFontCellHeight( pEditorRoot->m_pEditorView->GetCanvas(), pEditorRoot->m_pEditorCfgParam->GetZoomScale() );
			pCanvasLineInfoLast->m_uHeight = uEmptyLineHeight;
		}
	}

	// calculate uCLTopPos
	if ( containerLines.size() == 0 )
		uCLTopPos = 0;
	else {
		pCanvasLineInfoLast = containerLines[ containerLines.size() - 1 ];
		uCLTopPos = pCanvasLineInfoLast->m_uCLTopPos + pCanvasLineInfoLast->m_uHeight;
	}

	//
	pCanvasLineInfoNew = new CanvasLineInfo();
	pCanvasLineInfoNew->m_uHeight = 0;
	pCanvasLineInfoNew->m_uEndPosition = 0;
	pCanvasLineInfoNew->m_uCLTopPos = uCLTopPos;
	containerLines.push_back( pCanvasLineInfoNew );

	return pCanvasLineInfoNew;
}

void LineLayoutUtil::Clear( line_container_type& containerLines ) {
	line_container_type::iterator itInfo, iendInfo;
	CanvasLineInfo* pCanvasLineInfo = NULL;

	//
	iendInfo = containerLines.end();
	for ( itInfo = containerLines.begin(); itInfo!=iendInfo; ++itInfo ) {
		pCanvasLineInfo = (*itInfo);
		delete pCanvasLineInfo;
		pCanvasLineInfo = NULL;
	}
	containerLines.clear();
}
