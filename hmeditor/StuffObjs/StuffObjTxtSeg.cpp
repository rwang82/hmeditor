#include "stdafx.h"
#include "StuffObjTxtSeg.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorData.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorCfgParam.h"
#include "FontDepository.h"
#include "CaretObjTxtSeg.h"
#include "PositionObj.h"
#include "MemFuncPack.h"
#include "DataExportJson.h"
#include "StuffObjAttributeBase.h"
#include "StuffObjAttriFont.h"
#include "StuffObjAttriTxtClr.h"
#include "HMEditorMisc.h"
#include <assert.h>

#define DRAWTEXT_FORMAT_DEFAULT (DT_BOTTOM|DT_SINGLELINE|DT_NOPREFIX)
//
CStuffObjTxtSeg::CStuffObjTxtSeg( const string_type& strTxtData, unsigned int uFontId, COLORREF clrTxt, HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale )
: m_strTxtData( strTxtData )
, m_uFontId( uFontId )
, m_uNumCharLocation( 0 )
, m_uSegLocation( 0 )
, m_uLength( 0 )
, m_pSelDistrict( NULL )
, m_clrTxt( clrTxt )
, m_uZoomScaleCur( uZoomScale ) {
	FONTDEPOSITORY_INSTANCE->AddFontRef( m_uFontId );
	_Init( pEditorCanvas );
}

CStuffObjTxtSeg::~CStuffObjTxtSeg() {	
	_Clear();
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( m_uFontId );
}

void CStuffObjTxtSeg::_Init( HMEditorCanvas* pEditorCanvas ) {	
	_UpdateAllCharWidth( pEditorCanvas );
}

void CStuffObjTxtSeg::_Clear() {
	_ClearPickDistrict();
}

BOOL CStuffObjTxtSeg::_GetLength( unsigned int uCharIndexBegin, unsigned int uCharIndexEnd, unsigned int& uLenSum ) {
	if ( uCharIndexBegin > uCharIndexEnd ) 
		return FALSE;
	unsigned int uCharCount;
	unsigned int uLenCalc;
	unsigned int uIndex;
	
	uCharCount = m_containerCharWidth.size();
	if ( uCharIndexEnd > uCharCount )
		return FALSE;
	//
	uLenCalc = 0;
	for ( uIndex = 0; uIndex < uCharCount; ++uIndex ) {
		if ( uIndex < uCharIndexBegin )
			continue;
		if ( uIndex == uCharIndexEnd )
			break;
		uLenCalc += m_containerCharWidth[ uIndex ];
	}
	assert( uIndex == uCharIndexEnd );
	//
	uLenSum = uLenCalc;
	return TRUE;
}

BOOL CStuffObjTxtSeg::GetCharLeftPos( unsigned int uCharIndex, unsigned int& uXPosInCanvas, unsigned int& uCLIndex ) {
	assert( m_containerCharWidth.size() == m_strTxtData.length() );
	if ( uCharIndex > m_containerCharWidth.size() )
		return FALSE;
	unsigned int uCharCount = 0;
	unsigned int uCountTmp = 0;
	slinfo_container_type::const_iterator c_itSSLInfo, c_iendSSLInfo;
	const StuffSegmentLocationInfo* pSSLInfo = NULL;
	TxtSegMetaData* pTxtSegMetaData = NULL;
	unsigned int uCharIndexBegin;
	unsigned int uCharIndexEnd;
	unsigned int uLenCalc;

	//
	uCharCount = 0;
	c_iendSSLInfo = m_containerSLInfo.end();
	for ( c_itSSLInfo = m_containerSLInfo.begin(); c_itSSLInfo!=c_iendSSLInfo; ++c_itSSLInfo ) {
		pSSLInfo = (*c_itSSLInfo);
		pTxtSegMetaData = (TxtSegMetaData*)pSSLInfo->m_pMetaData;
		assert( pTxtSegMetaData );
		uCountTmp = pTxtSegMetaData->m_strTxtSegData.length();
		if ( uCharIndex >= uCharCount && uCharIndex < ( uCharCount + uCountTmp ) ) {
			uCharIndexBegin = uCharCount;
			uCharIndexEnd = uCharIndex;
			if ( !_GetLength( uCharIndexBegin, uCharIndexEnd, uLenCalc ) ) {
				assert( FALSE );
				return FALSE;
			}
			//
			uXPosInCanvas = pSSLInfo->m_uPosStart + uLenCalc;
			uCLIndex = pSSLInfo->m_uLineIndex;
			return TRUE;
		}
		//
		uCharCount += uCountTmp;
	}
	if ( ( c_itSSLInfo == c_iendSSLInfo ) && ( uCharIndex == uCharCount ) ) {
		pSSLInfo = (*m_containerSLInfo.rbegin());
		uXPosInCanvas = pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace;
		uCLIndex = pSSLInfo->m_uLineIndex;
		return TRUE;
	}

	assert( FALSE );
	return FALSE;
}

void CStuffObjTxtSeg::_SetTxtClr( COLORREF clr ) {
	m_clrTxt = clr;
}

void CStuffObjTxtSeg::_SetFontId( unsigned int uFontId, HMEditorRoot* pEditorRoot ) {
	if ( ( m_uFontId == uFontId ) || !pEditorRoot )
		return;
	FONTDEPOSITORY_INSTANCE->AddFontRef( uFontId );
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( m_uFontId );
	//
	m_uFontId = uFontId;
	//
	_UpdateAllCharWidth( pEditorRoot->m_pEditorView->GetCanvas() );
}

BOOL CStuffObjTxtSeg::HitTestChar( unsigned int uLineNum, unsigned int xPosHitInCanvas, unsigned int& uCharIndexHit ) {
	return _HitTestChar( uLineNum, xPosHitInCanvas, uCharIndexHit );
}

BOOL CStuffObjTxtSeg::_HitTestChar( unsigned int uLineNum, unsigned int xPosHitInCanvas, unsigned int& uCharIndexHit ) {
	slinfo_container_type::iterator itSLInfo, iendSLInfo;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	unsigned int uSpaceSum = 0;
	unsigned int uIndexChar = 0;
	
	uSpaceSum = 0;
	iendSLInfo = m_containerSLInfo.end();
	for ( itSLInfo = m_containerSLInfo.begin(); itSLInfo<iendSLInfo; ++itSLInfo ) {
		pSSLInfo = (*itSLInfo);
		if ( pSSLInfo->m_uLineIndex == uLineNum ) {
			if ( xPosHitInCanvas < pSSLInfo->m_uPosStart ) {
				if ( !_HitTestChar( (uSpaceSum + 0), uIndexChar ) )
					return FALSE;
			} else if ( xPosHitInCanvas <= ( pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace ) ) {		
				if ( !_HitTestChar( (uSpaceSum + ( xPosHitInCanvas - pSSLInfo->m_uPosStart ) ), uIndexChar ) )
					return FALSE;
			} else {
				if ( !_HitTestChar( (uSpaceSum + pSSLInfo->m_uSpace ), uIndexChar ) )
					return FALSE;
			}
			
			uCharIndexHit = uIndexChar;
			return TRUE;
		} 
		uSpaceSum += pSSLInfo->m_uSpace;
	}
	
	return FALSE;
}

BOOL CStuffObjTxtSeg::_HitTestChar( unsigned int uSpaceSum, unsigned int& uIndexChar ) {
	charwidth_container_type::iterator itCharWidth, iendCharWidth;
	unsigned int uSpaceCalc = 0;
	unsigned int uIndexTmp = 0;

	uIndexTmp = 0;
	uSpaceCalc = 0;
	iendCharWidth = m_containerCharWidth.end();
	for ( itCharWidth = m_containerCharWidth.begin(); itCharWidth<iendCharWidth; ++itCharWidth ) {
		if ( uSpaceSum <= uSpaceCalc +( *itCharWidth )/2 ) {
			uIndexChar = uIndexTmp;// the first half of character will be hit.
			return TRUE;
		}
		uSpaceCalc += (*itCharWidth);
		++uIndexTmp;
	}
	if ( itCharWidth == iendCharWidth ) {
		if ( uSpaceSum <= uSpaceCalc ) { // check the last character 's backward half hit.
			uIndexChar = uIndexTmp;
			return TRUE;
		}
	}

	return FALSE;
}

BOOL CStuffObjTxtSeg::_EraseChar( unsigned int uPosCharIndex, unsigned int uCount, string_type& strDataErased ) {
	assert( m_strTxtData.length() == m_containerCharWidth.size() );
	if ( ( m_strTxtData.length() != m_containerCharWidth.size() ) )
		return FALSE;
	if ( uPosCharIndex + uCount > m_strTxtData.length() )
		return FALSE;
	
	strDataErased.clear();
	strDataErased.append( m_strTxtData.c_str() + uPosCharIndex, uCount );
	m_strTxtData.erase( uPosCharIndex, uCount );
	return TRUE;
}

BOOL CStuffObjTxtSeg::_InsertString( unsigned int uPosCharIndex, const string_type& strData ) {
	assert( m_strTxtData.length() == m_containerCharWidth.size() );
	if ( ( m_strTxtData.length() != m_containerCharWidth.size() ) )
		return FALSE;
	assert( uPosCharIndex <= m_strTxtData.length() );
	
	m_strTxtData.insert( uPosCharIndex, strData.c_str() );
	return TRUE;
}

BOOL CStuffObjTxtSeg::_CreateZoomScaledFontId( unsigned int uFontIdOrigin, unsigned int& uFontIdZoomScale ) {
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

void CStuffObjTxtSeg::_UpdateAllCharWidth( HMEditorCanvas* pEditorCanvas ) {
	if ( !pEditorCanvas )
		return;
	RECT rcCalc;
	TCHAR szCharData[2];
	unsigned int uIndex, uCount;
	unsigned int uTxtHeight;
	unsigned int uFontIdZoomScale;
	unsigned int uFontIdOld;
	unsigned int uCharIndex;
	unsigned int uLenSeg;
	const TxtBreakSeg* pSeg;
	
	// get uFontIdZoomScale
	if ( !_CreateZoomScaledFontId( m_uFontId, uFontIdZoomScale ) ) {
		assert( FALSE );
		return;
	}
	CMemFuncPack mfpkReleaseFontId( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdZoomScale );
	// get uFontIdOld
	uFontIdOld = pEditorCanvas->GetCurFontId();
	FONTDEPOSITORY_INSTANCE->AddFontRef( uFontIdOld );
	CMemFuncPack mfpkReleaseFontIdOldRef( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdOld );
	CMemFuncPack mfpkSetFontOld( pEditorCanvas, &HMEditorCanvas::SetFont, uFontIdOld );
	//
	if ( !pEditorCanvas->SetFont( uFontIdZoomScale ) )
		return; //failed.
	m_uLength = 0;
	m_containerCharWidth.clear();
	szCharData[1] = _T('\0');
	uTxtHeight = GetHeight();
	//
	::SetRect( &rcCalc, 0, 0, 5, uTxtHeight );
	uCount = m_strTxtData.length();
	for ( uIndex = 0; uIndex<uCount; ++uIndex ) {
		szCharData[0] = m_strTxtData[uIndex];
		pEditorCanvas->DrawText( szCharData, 1, &rcCalc, DT_CALCRECT|DRAWTEXT_FORMAT_DEFAULT );
		m_containerCharWidth.push_back( (SHORT)(rcCalc.right - rcCalc.left) );
		m_uLength += ( rcCalc.right - rcCalc.left );
	}

	// break segments: SPACE runs, single CJK characters and atomic WORD
	// runs, each with the sum of its chars' widths. the char cursor and
	// the segment cursor are reset together by _ReleaseSpace().
	TxtBreaker::Break( m_strTxtData.c_str(), (unsigned int)uCount, m_containerSeg );
	m_containerSegWidth.clear();
	uCount = (unsigned int)m_containerSeg.size();
	for ( uIndex = 0; uIndex<uCount; ++uIndex ) {
		pSeg = &m_containerSeg[ uIndex ];
		uLenSeg = 0;
		for ( uCharIndex = pSeg->m_uCharBegin; uCharIndex < pSeg->m_uCharEnd; ++uCharIndex )
			uLenSeg += m_containerCharWidth[ uCharIndex ];
		m_containerSegWidth.push_back( uLenSeg );
	}
}

unsigned int CStuffObjTxtSeg::GetHeight() {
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

unsigned int CStuffObjTxtSeg::GetLength() {
	return m_uLength;
}
/////////////////////////////////////////////////////////////////////////
//
//	xxxxxxxxxxxxxxxxxxxxxxxxxXXXXXXXXXXXXXXXXXXXxxxxxxxxxxxxxxxxxxxxxxxxx
//  | - unpick district 1 - | - pick district - | - unpick district 2 - |
//
/////////////////////////////////////////////////////////////////////////
void CStuffObjTxtSeg::Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View ) {
	if ( !pEditorRoot || !pEditorCanvas ) return;
	slinfo_container_type::iterator itSLI, iendSLI;
	StuffSegmentLocationInfo* pSTInfo = NULL;
	TxtSegMetaData* pTxtSegMetaData = NULL;
	CanvasLineInfo* pCLInfo = NULL;
	RECT rcShow;
	unsigned int uCharSum = 0;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
	unsigned int uFontIdZoomScale;
	unsigned int uFontIdOld;
	COLORREF clrTxtOld;
	
	pEditorLayoutEngine = pEditorRoot->m_pEditorLayoutEngine;
	// get uFontIdZoomScale
	if ( !_CreateZoomScaledFontId( m_uFontId, uFontIdZoomScale ) ) {
		assert( FALSE );
		return; 
	}
	CMemFuncPack mfpkReleaseFontId( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdZoomScale );
	// get uFontIdOld
	uFontIdOld = pEditorCanvas->GetCurFontId();
	FONTDEPOSITORY_INSTANCE->AddFontRef( uFontIdOld );
	CMemFuncPack mfpkReleaseFontIdOld( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdOld );
	CMemFuncPack mfpkSetFontOld( pEditorCanvas, &HMEditorCanvas::SetFont, uFontIdOld );
	//
	if ( !pEditorCanvas->SetFont( uFontIdZoomScale ) )
		return;
	//
	uCharSum = 0;
	iendSLI = m_containerSLInfo.end();
	for ( itSLI = m_containerSLInfo.begin(); itSLI<iendSLI; ++itSLI ) {
		pSTInfo = *itSLI;
		// 
		pTxtSegMetaData = (TxtSegMetaData*)pSTInfo->m_pMetaData;
		if ( !m_pSelDistrict ) {
			//
			if ( !_GetRect( pEditorLayoutEngine, pSTInfo, rcShow ) ) {
				assert( FALSE );
				return;
			}
			//
			clrTxtOld = pEditorCanvas->SetTextColor( m_clrTxt );
			pEditorCanvas->DrawText( pTxtSegMetaData->m_strTxtSegData.c_str(), pTxtSegMetaData->m_strTxtSegData.length(), &rcShow, DRAWTEXT_FORMAT_DEFAULT, bUpdate2View );
			pEditorCanvas->SetTextColor( clrTxtOld );
#ifdef _REDLINE_DEBUG
			{ // just for debug.
				pEditorCanvas->DrawRectFrame( rcShow, RGB( 255,0,0 ), bUpdate2View );
			}
#endif //_REDLINE_DEBUG
		} else {
			if ( ( m_pSelDistrict->m_uIndexSelCharEnd <= uCharSum )
				|| ( m_pSelDistrict->m_uIndexSelCharBegin >= uCharSum + pTxtSegMetaData->m_strTxtSegData.length() ) ) {
				//
				if ( !_GetRect( pEditorLayoutEngine, pSTInfo, rcShow ) ) {
					assert( FALSE );
					return;
				}
				//
				clrTxtOld = pEditorCanvas->SetTextColor( m_clrTxt );
				pEditorCanvas->DrawText( pTxtSegMetaData->m_strTxtSegData.c_str(), pTxtSegMetaData->m_strTxtSegData.length(), &rcShow, DRAWTEXT_FORMAT_DEFAULT, bUpdate2View );
				pEditorCanvas->SetTextColor( clrTxtOld );
#ifdef _REDLINE_DEBUG
				{ // just for debug.
					pEditorCanvas->DrawRectFrame( rcShow, RGB( 255,0,0 ), bUpdate2View );
				}
#endif //_REDLINE_DEBUG
			} else {
				// make sure pick range in current canvas line.
				unsigned int uCharIndexPickBegin;
				unsigned int uCharIndexPickEnd;
				unsigned int uStringLenDraw = 0;
				unsigned int uCLTopPos = 0;
				unsigned int uXPosBegin = 0;
				const TCHAR* pTxtSegDataBegin = NULL;
				
				uCharIndexPickBegin = max( uCharSum, m_pSelDistrict->m_uIndexSelCharBegin );
				uCharIndexPickEnd = min( uCharSum + pTxtSegMetaData->m_strTxtSegData.length(), m_pSelDistrict->m_uIndexSelCharEnd );
				if ( uCharIndexPickBegin == uCharIndexPickEnd ) {
					//
					if ( !_GetRect( pEditorLayoutEngine, pSTInfo, rcShow ) ) {
						assert( FALSE );
						return;
					}
					//
					clrTxtOld = pEditorCanvas->SetTextColor( m_clrTxt );
					pEditorCanvas->DrawText( pTxtSegMetaData->m_strTxtSegData.c_str(), pTxtSegMetaData->m_strTxtSegData.length(), &rcShow, DRAWTEXT_FORMAT_DEFAULT, bUpdate2View );
					clrTxtOld = pEditorCanvas->SetTextColor( clrTxtOld );
#ifdef _REDLINE_DEBUG
					{ // just for debug.
						pEditorCanvas->DrawRectFrame( rcShow, RGB( 255,0,0 ), bUpdate2View );
					}
#endif //_REDLINE_DEBUG
					continue;
				}
				if ( uCharIndexPickEnd <= uCharIndexPickBegin ) {
					assert( FALSE );
					return;
				}
				//
				uXPosBegin = pSTInfo->m_uPosStart;
				pCLInfo = pEditorLayoutEngine->GetCanvasLineInfo( pSTInfo->m_uLineIndex );
				if ( !pCLInfo ) {
					assert( FALSE );
					return;
				}
				if ( !pEditorLayoutEngine->GetLineTopPositon( pSTInfo->m_uLineIndex, uCLTopPos ) ) {
					assert( FALSE );
					return;
				}
				// draw unpick district 1
				if ( uCharSum != uCharIndexPickBegin ) {
					//
					pTxtSegDataBegin = pTxtSegMetaData->m_strTxtSegData.c_str();
					//
					uStringLenDraw = uCharIndexPickBegin - uCharSum;
					//
					if ( !_GetRectByCharRange( uCLTopPos, pCLInfo->m_uHeight, uXPosBegin, uCharSum, uCharIndexPickBegin, rcShow ) ) {
						assert( FALSE );
						return;
					}
					//
					clrTxtOld = pEditorCanvas->SetTextColor( m_clrTxt );
					pEditorCanvas->DrawText( pTxtSegDataBegin, uStringLenDraw, &rcShow, DRAWTEXT_FORMAT_DEFAULT, bUpdate2View );
					pEditorCanvas->SetTextColor( clrTxtOld );
					uXPosBegin += ( rcShow.right - rcShow.left );
				}
				// draw pick district
				if ( uCharIndexPickBegin != uCharIndexPickEnd ) {
					assert( uCharIndexPickEnd > uCharIndexPickBegin );
					COLORREF clrTextOld;
					COLORREF clrBkOld;
					
					//
					pTxtSegDataBegin = pTxtSegMetaData->m_strTxtSegData.c_str() + ( uCharIndexPickBegin - uCharSum );
					//
					uStringLenDraw = uCharIndexPickEnd - uCharIndexPickBegin;
					if ( !_GetRectByCharRange( uCLTopPos, pCLInfo->m_uHeight, uXPosBegin, uCharIndexPickBegin, uCharIndexPickEnd, rcShow ) ) {
						assert( FALSE );
						return;
					}
					// do draw text.
					clrBkOld = pEditorCanvas->SetBkColor( pEditorRoot->m_pEditorCfgParam->GetClrTxtSelBk() );
					clrTextOld = pEditorCanvas->SetTextColor( pEditorRoot->m_pEditorCfgParam->GetClrTxtSel() );
					pEditorCanvas->DrawText( pTxtSegDataBegin, uCharIndexPickEnd - uCharIndexPickBegin, &rcShow, DRAWTEXT_FORMAT_DEFAULT, bUpdate2View );
					pEditorCanvas->SetTextColor( clrTextOld );
					pEditorCanvas->SetBkColor( clrBkOld );
					//
					uXPosBegin += ( rcShow.right - rcShow.left );
				}
				// draw unpick district 2
				if ( uCharSum + pTxtSegMetaData->m_strTxtSegData.length() != uCharIndexPickEnd ) {
					assert( uCharIndexPickEnd < uCharSum + pTxtSegMetaData->m_strTxtSegData.length() );
					//
					pTxtSegDataBegin = pTxtSegMetaData->m_strTxtSegData.c_str() + ( uCharIndexPickEnd - uCharSum );
					//
					uStringLenDraw = uCharSum + pTxtSegMetaData->m_strTxtSegData.length() - uCharIndexPickEnd;
					if ( !_GetRectByCharRange( uCLTopPos, pCLInfo->m_uHeight, uXPosBegin, uCharIndexPickEnd, uCharSum + pTxtSegMetaData->m_strTxtSegData.length(), rcShow ) ) {
						assert( FALSE );
						return;
					}
					//
					clrTxtOld = pEditorCanvas->SetTextColor( m_clrTxt );
					pEditorCanvas->DrawText( pTxtSegDataBegin, uStringLenDraw, &rcShow, DRAWTEXT_FORMAT_DEFAULT, bUpdate2View );
					pEditorCanvas->SetTextColor( clrTxtOld );
					uXPosBegin += ( rcShow.right - rcShow.left );
				}
#ifdef _REDLINE_DEBUG
				// // just for debug.
				if ( !_GetRect( pEditorLayoutEngine, pSTInfo, rcShow ) ) {
					assert( FALSE );
					return;
				}
				{ // just for debug.
					pEditorCanvas->DrawRectFrame( rcShow, RGB( 255,0,0 ), bUpdate2View );
				}
#endif //_REDLINE_DEBUG

			}
	
			uCharSum += pTxtSegMetaData->m_strTxtSegData.length();
		}
	}
	
}

void CStuffObjTxtSeg::_DeleteLocationMetaData( void* pMetaData ) {
	TxtSegMetaData* pTxtSegMetaData = (TxtSegMetaData*)pMetaData;
	delete pTxtSegMetaData;
	pTxtSegMetaData = NULL;
}

BOOL CStuffObjTxtSeg::_GetRectByCharRange( unsigned int uCLTopPos, unsigned int uHeight, unsigned int uXPosBegin, unsigned int uCharIndexBegin, unsigned int uCharIndexEnd, RECT& rectDest ) {
	if ( uCharIndexEnd < uCharIndexBegin ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uCharCount;
	unsigned int uCharIndex;
	unsigned int uWidthSum;

	uCharCount = m_containerCharWidth.size();
	if ( uCharIndexBegin >= uCharCount || uCharIndexEnd > uCharCount ) {
		assert( FALSE );
		return FALSE;
	}
	//
	uWidthSum = 0;
	for ( uCharIndex = uCharIndexBegin; uCharIndex< uCharIndexEnd; ++uCharIndex ) {
		uWidthSum += m_containerCharWidth[ uCharIndex ];
	}
	//
	rectDest.left = uXPosBegin; 
	rectDest.right = uXPosBegin + uWidthSum;
	rectDest.top = uCLTopPos;
	rectDest.bottom = uCLTopPos + uHeight;
	return TRUE;
}

BOOL CStuffObjTxtSeg::_GetSelCharIndexBegin( const PosObjBase* pPosObjForward, unsigned int& uPosCharIndex, HMEditorRoot* pEditorRoot ) const {
	unsigned int uCLIndexForward;
	unsigned int uXPosForward;
	unsigned int uStuffObjHeightForward;
	unsigned int uSSLInfoCount;
	unsigned int uCharNumCalc;
	unsigned int uCharIndexInCurLine;
	unsigned int uLenCalcInCurLine;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	TxtSegMetaData* pTxtSegMetaData = NULL;

	if ( !pPosObjForward->GetPosition( uCLIndexForward, uXPosForward, uStuffObjHeightForward, pEditorRoot ) )
		return FALSE;
	uCharNumCalc = 0;
	uSSLInfoCount = m_containerSLInfo.size();
	for ( unsigned int uSSLInfoIndex = 0; uSSLInfoIndex<uSSLInfoCount; ++uSSLInfoIndex ) {
		pSSLInfo = m_containerSLInfo[ uSSLInfoIndex ];
		pTxtSegMetaData = ( TxtSegMetaData* )pSSLInfo->m_pMetaData;
		//
		if ( pSSLInfo->m_uLineIndex > uCLIndexForward ) {
			uPosCharIndex = 0;
			return TRUE;
		} else if ( pSSLInfo->m_uLineIndex == uCLIndexForward ) {
			uLenCalcInCurLine = pSSLInfo->m_uPosStart;
			for ( uCharIndexInCurLine = 0; uCharIndexInCurLine<pTxtSegMetaData->m_strTxtSegData.size(); ++uCharIndexInCurLine ) {
				if (  uLenCalcInCurLine + m_containerCharWidth[ uCharNumCalc + uCharIndexInCurLine ] > uXPosForward ) {
					break;
				}
				uLenCalcInCurLine += m_containerCharWidth[ uCharNumCalc + uCharIndexInCurLine ];
			}
			uPosCharIndex = uCharNumCalc + uCharIndexInCurLine;
			return TRUE;
		}
		uCharNumCalc += pTxtSegMetaData->m_strTxtSegData.length();
	}
	
	return FALSE;
}

BOOL CStuffObjTxtSeg::_GetSelCharIndexEnd( const PosObjBase* pPosObjBackward, unsigned int& uPosCharIndex, HMEditorRoot* pEditorRoot ) const {
	unsigned int uCLIndexBackward;
	unsigned int uXPosBackward;
	unsigned int uSSLInfoCount;
	unsigned int uCharNumCalc;
	unsigned int uCharIndexInCurLine;
	unsigned int uLenCalcInCurLine;
	unsigned int uStuffObjHeightBackward;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	TxtSegMetaData* pTxtSegMetaData = NULL;

	if ( !pPosObjBackward->GetPosition( uCLIndexBackward, uXPosBackward, uStuffObjHeightBackward, pEditorRoot ) )
		return FALSE;
	uCharNumCalc = 0;
	uSSLInfoCount = m_containerSLInfo.size();
	for ( unsigned int uSSLInfoIndex = 0; uSSLInfoIndex<uSSLInfoCount; ++uSSLInfoIndex ) {
		pSSLInfo = m_containerSLInfo[ uSSLInfoIndex ];
		pTxtSegMetaData = ( TxtSegMetaData* )pSSLInfo->m_pMetaData;
		//
		if ( pSSLInfo->m_uLineIndex > uCLIndexBackward ) {
			return FALSE;
		} else if ( pSSLInfo->m_uLineIndex == uCLIndexBackward ) {
			uLenCalcInCurLine = pSSLInfo->m_uPosStart;
			for ( uCharIndexInCurLine = 0; uCharIndexInCurLine<pTxtSegMetaData->m_strTxtSegData.size(); ++uCharIndexInCurLine ) {
				if (  uLenCalcInCurLine + m_containerCharWidth[ uCharNumCalc + uCharIndexInCurLine ] > uXPosBackward ) {
					break;
				}
				uLenCalcInCurLine += m_containerCharWidth[ uCharNumCalc + uCharIndexInCurLine ];
			}
			uPosCharIndex = uCharNumCalc + uCharIndexInCurLine;
			return TRUE;
		}
		uCharNumCalc += pTxtSegMetaData->m_strTxtSegData.length();
	}

	uPosCharIndex = m_containerCharWidth.size();
	return TRUE;
}

void CStuffObjTxtSeg::_MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged ) {
	assert( pPosObjForward && pPosObjBackward && pEditorRoot );

	TxtSegSelDistrict* pSelDistrict = NULL;
	unsigned int uIndexSelCharBegin;
	unsigned int uIndexSelCharEnd;
	
	// get uIndexSelCharBegin
	if ( !_GetSelCharIndexBegin( pPosObjForward, uIndexSelCharBegin, pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	// get uIndexSelCharEnd
	if ( !_GetSelCharIndexEnd( pPosObjBackward, uIndexSelCharEnd, pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	// check uIndexSelCharBegin and uIndexSelCharEnd
	assert( uIndexSelCharBegin <= uIndexSelCharEnd );
	if ( uIndexSelCharBegin > uIndexSelCharEnd ) {
		_ClearPickDistrict();
		return;
	}
	
	if ( m_pSelDistrict ) {
		if ( ( m_pSelDistrict->m_uIndexSelCharBegin == uIndexSelCharBegin ) && ( m_pSelDistrict->m_uIndexSelCharEnd == uIndexSelCharEnd ) ) {
			bStateChanged = FALSE;
		}
	} else {
		m_pSelDistrict = new TxtSegSelDistrict();
	}
	m_pSelDistrict->m_uIndexSelCharBegin = uIndexSelCharBegin;
	m_pSelDistrict->m_uIndexSelCharEnd = uIndexSelCharEnd;
	
	return;
}

void CStuffObjTxtSeg::_ClearPickDistrict() {
	if ( m_pSelDistrict )
		delete m_pSelDistrict;
	m_pSelDistrict = NULL;
}

void CStuffObjTxtSeg::_SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot ) {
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
	case STUFFOBJATTRIBUTETYPE_TEXT_COLOR:
		{
			StuffObjAttriTxtClr* pStuffObjAttriTxtClr = NULL;

			pStuffObjAttriTxtClr = (StuffObjAttriTxtClr*)pStuffObjAttribute;
			_SetTxtClr( pStuffObjAttriTxtClr->GetColor() );
		}
		break;
	default:
		break;
	}
}

void CStuffObjTxtSeg::_SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return;
	}
	if ( uZoomScale == m_uZoomScaleCur )
		return;
	//
	m_uZoomScaleCur = uZoomScale;
	//
	_UpdateAllCharWidth( pEditorRoot->m_pEditorView->GetCanvas() );
}

BOOL CStuffObjTxtSeg::_CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData ) {
	if ( m_uNumCharLocation >= m_strTxtData.length() )
		return FALSE;
	unsigned int uCharCount = (unsigned int)m_strTxtData.length();
	unsigned int uLenSum = 0;
	unsigned int uLenSeg;
	unsigned int uLenFill;
	unsigned int uCharPosStart = m_uNumCharLocation;
	unsigned int uSegPlaced = 0;      // whole segments placed on this line slice
	unsigned int uLastSegBegin = 0;   // the last whole segment placed: its first char
	unsigned int uLastSegLen = 0;     // ... and its width
	BOOL bLocation = FALSE;
	BOOL bFilled;
	TxtSegMetaData* pTxtSegMetaData = NULL;
	const TxtBreakSeg* pSeg = NULL;

	// segments place whole: a WORD run (latin word, digits, punctuation)
	// or a SPACE run moves to the next line as one unit unless it fits
	// entirely, so latin words no longer break at any character. a single
	// CJK character is a segment of its own, which keeps CJK text
	// per-character breaking. a WORD wider than the canvas falls back to
	// per-character filling at a line start (the emergency path below).
	// kinsoku: a closing punctuation that would open the next line pushes
	// the last segment placed here down with it, and an opening punctuation
	// is placed only together with the segment after it.
	while ( m_uNumCharLocation < uCharCount ) {
		pSeg = &m_containerSeg[ m_uSegLocation ];

		if ( m_uNumCharLocation == pSeg->m_uCharBegin ) {
			uLenSeg = m_containerSegWidth[ m_uSegLocation ];
			// kinsoku, the line-end rule: an opening punctuation must not be
			// left at the end of a line - it goes down with the segment after
			// it unless both fit here (or nothing follows it in this run)
			if ( pSeg->m_bNoLineEnd && ( m_uSegLocation + 1 < m_containerSeg.size() )
				&& ( uLenSum + uLenSeg + m_containerSegWidth[ m_uSegLocation + 1 ] > uSpaceOffer )
				&& ( ( uLenSum != 0 ) || ( uPosStart != 0 ) ) )
				break;
			if ( uLenSum + uLenSeg <= uSpaceOffer ) {
				uLenSum += uLenSeg;
				m_uNumCharLocation = pSeg->m_uCharEnd;
				++m_uSegLocation;
				bLocation = TRUE;
				uLastSegBegin = pSeg->m_uCharBegin;
				uLastSegLen = uLenSeg;
				++uSegPlaced;
				continue;
			}
			if ( ( uLenSum != 0 ) || ( uPosStart != 0 ) ) {
				// kinsoku, the line-start rule: a closing punctuation must not
				// open the next line - push the last segment placed here down
				// with it, but only while something else stays on the line, or
				// on a fresh line where the forced-first-character fallback
				// below re-places the pushed character (never a zero-width slice)
				if ( pSeg->m_bNoLineStart && ( ( uSegPlaced >= 2 ) || ( uPosStart == 0 ) ) ) {
					uLenSum -= uLastSegLen;
					m_uNumCharLocation = uLastSegBegin;
					--m_uSegLocation;
					--uSegPlaced;
					if ( uSegPlaced == 0 )
						bLocation = FALSE;
				}
				break;   // the rest belongs to the next line (_IsNeedNewCanvasLine asks for it)
			}
			// a fresh line and a segment wider than it: fall through and
			// fill the segment one character at a time
		}
		// the emergency fill: a segment wider than the line at its start,
		// and the continuation of one an emergency fill split. the first
		// character is forced so the line always makes progress.
		uLenFill = 0;
		bFilled = FALSE;
		while ( ( m_uNumCharLocation < pSeg->m_uCharEnd )
			&& ( ( uLenSum + uLenFill + m_containerCharWidth[ m_uNumCharLocation ] <= uSpaceOffer ) || !bFilled ) ) {
			uLenFill += m_containerCharWidth[ m_uNumCharLocation ];
			++m_uNumCharLocation;
			bFilled = TRUE;
		}
		uLenSum += uLenFill;
		if ( bFilled )
			bLocation = TRUE;
		uSegPlaced = 0;   // an emergency-filled segment is not a push-down candidate
		if ( m_uNumCharLocation == pSeg->m_uCharEnd )
			++m_uSegLocation;   // the segment completed - go on with the next one
		else
			break;   // the line ran out inside the segment
	}
	//
	if ( !bLocation ) { // uSpaceOffer can't hold one character, so the uSpaceEat maybe bigger than uSpaceOffer
		if ( uPosStart == 0 )  {
			uLenSum = m_containerCharWidth[ m_uNumCharLocation ];
			++m_uNumCharLocation;
			if ( m_uNumCharLocation >= m_containerSeg[ m_uSegLocation ].m_uCharEnd )
				++m_uSegLocation;
		} else {
			assert( FALSE );
			return FALSE; //
		}
	}
	//
	pTxtSegMetaData = new TxtSegMetaData();
	pTxtSegMetaData->m_strTxtSegData.append( m_strTxtData.c_str() + uCharPosStart, (m_uNumCharLocation - uCharPosStart) );
	*ppMetaData = pTxtSegMetaData;

	uSpaceEat = uLenSum;
	return TRUE;
}

BOOL CStuffObjTxtSeg::_IsNeedNewCanvasLine( unsigned int uCurPosStart, unsigned int uSpaceOffer, unsigned int uSpaceNeed ) {
	assert( m_uNumCharLocation < m_containerCharWidth.size() );
	if ( m_uNumCharLocation >= m_containerCharWidth.size() )
		return FALSE;
	const TxtBreakSeg* pSeg = &m_containerSeg[ m_uSegLocation ];
	unsigned int uLenNeeded;

	// a segment still being filled asks for room for its next character;
	// one at its beginning asks for its whole width, which is what keeps
	// a WORD unbroken: it goes to the next line rather than splitting here.
	// kinsoku: the pair constraints are priced in here too, so a line that
	// cannot honour them is left BEFORE the fill runs - a segment followed
	// by a closing punctuation needs room for both (the fill pushes the last
	// segment down when several were placed in one slice; this covers the
	// re-entry after that push), and an opening punctuation needs room for
	// the segment after it as well
	if ( m_uNumCharLocation == pSeg->m_uCharBegin ) {
		uLenNeeded = m_containerSegWidth[ m_uSegLocation ];
		if ( m_uSegLocation + 1 < m_containerSeg.size() ) {
			if ( m_containerSeg[ m_uSegLocation + 1 ].m_bNoLineStart || pSeg->m_bNoLineEnd )
				uLenNeeded += m_containerSegWidth[ m_uSegLocation + 1 ];
		}
	} else {
		uLenNeeded = m_containerCharWidth[ m_uNumCharLocation ];
	}

	return ( uCurPosStart != 0 ) && ( uLenNeeded > uSpaceOffer );
}

void CStuffObjTxtSeg::_ReleaseSpace() {
	StuffObjBase::_ReleaseSpace();
	m_uNumCharLocation = 0;
	m_uSegLocation = 0;
}

BOOL CStuffObjTxtSeg::CloneForwardHalfPart( const PosObjBase* pPosObj, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObj || !ppStuffObjClone )
		return FALSE;
	unsigned int uStuffObjIndexHit;
	StuffObjBase* pStuffObjHit = NULL;
	unsigned int uPosCharBegin;
	string_type strSubForwardHalfPart;

	if ( !pPosObj->HitTest( uStuffObjIndexHit, pEditorRoot ) )
		return FALSE; 
	pStuffObjHit = pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndexHit );
	if ( !pStuffObjHit || ( pStuffObjHit->GetId() != m_idStuffObj ) )
		return FALSE;

	// get uPosCharBegin.
	if ( !_GetSelCharIndexBegin( pPosObj, uPosCharBegin, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( uPosCharBegin == 0 )
		return FALSE;
	else {
		strSubForwardHalfPart = m_strTxtData.substr( 0, uPosCharBegin );
		*ppStuffObjClone = new CStuffObjTxtSeg( strSubForwardHalfPart, m_uFontId, m_clrTxt, pEditorRoot->m_pEditorView->GetCanvas(), m_uZoomScaleCur );
		return TRUE;
	}

	assert( FALSE );
	return FALSE;
}

BOOL CStuffObjTxtSeg::CloneBackwardHalfPart( const PosObjBase* pPosObj, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObj || !ppStuffObjClone )
		return FALSE;
	unsigned int uStuffObjIndexHit;
	StuffObjBase* pStuffObjHit = NULL;
	unsigned int uPosCharEnd;
	string_type strSubBackwardHalfPart;

	if ( !pPosObj->HitTest( uStuffObjIndexHit, pEditorRoot ) )
		return FALSE; 
	pStuffObjHit = pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndexHit );
	if ( !pStuffObjHit || ( pStuffObjHit->GetId() != m_idStuffObj ) )
		return FALSE;
	// get uPosCharEnd
	if ( !_GetSelCharIndexEnd( pPosObj, uPosCharEnd, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( uPosCharEnd >= m_containerCharWidth.size() )
		return FALSE;
	else {
		strSubBackwardHalfPart = m_strTxtData.substr( uPosCharEnd, ( m_containerCharWidth.size() - uPosCharEnd ) );
		*ppStuffObjClone = new CStuffObjTxtSeg( strSubBackwardHalfPart, m_uFontId, m_clrTxt, pEditorRoot->m_pEditorView->GetCanvas(), m_uZoomScaleCur );
		return TRUE;
	}

	assert( FALSE );
	return FALSE;	
}

BOOL CStuffObjTxtSeg::CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	if ( !pPosObjBegin || !pPosObjEnd || !ppStuffObjClone ) {
		assert( FALSE );
		return FALSE;
	}
	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	unsigned int uPosCharBegin;
	unsigned int uPosCharEnd;
	string_type strSubNeedClone;
	
	if ( pPosObjBegin->IsLessEqual( pPosObjEnd, pEditorRoot ) ) {
		pPosObjForward = pPosObjBegin;
		pPosObjBackward = pPosObjEnd;
	} else {
		pPosObjForward = pPosObjEnd;
		pPosObjBackward = pPosObjBegin;
	}
	//
	if ( !IsInRange( pPosObjBegin, pPosObjEnd, pEditorRoot ) ) {
		return FALSE;
	}

	// get uPosCharBegin.
	if ( !_GetSelCharIndexBegin( pPosObjForward, uPosCharBegin, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	// get uPosCharEnd
	if ( !_GetSelCharIndexEnd( pPosObjBackward, uPosCharEnd, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	//
	if ( uPosCharBegin == uPosCharEnd )
		return FALSE;
	// get substr
	strSubNeedClone = m_strTxtData.substr( uPosCharBegin, ( uPosCharEnd - uPosCharBegin ) );
	*ppStuffObjClone = new CStuffObjTxtSeg( strSubNeedClone, m_uFontId, m_clrTxt, pEditorRoot->m_pEditorView->GetCanvas(), m_uZoomScaleCur );

	return TRUE;
}

CaretObjBase* CStuffObjTxtSeg::_CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {
	CaretObjTxtSeg* pNewCaretObj = NULL;
	unsigned int uCharIndexHit;

	if ( !_HitTestChar( uLineNum, xPosHitInCanvas, uCharIndexHit ) )
		return NULL;
	
	pNewCaretObj = new CaretObjTxtSeg( pEditorRoot, xPosHitInCanvas, m_idStuffObj, uCharIndexHit, uLineNum );
	return pNewCaretObj;
}

PosObjBase* CStuffObjTxtSeg::_CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot ) {
	CPosObjTxtSeg* pPosObjTxtSeg = NULL;
	unsigned int uCharIndexHit;

	if ( !_HitTestChar( uLineNum, xPosHitInCanvas, uCharIndexHit ) )
		return NULL;
	
	pPosObjTxtSeg = new CPosObjTxtSeg( m_idStuffObj, uCharIndexHit, uLineNum );
	return pPosObjTxtSeg;
}

void CStuffObjTxtSeg::GetAttributes( stuffobjattri_container_type& containerAttri, const HMEditorRoot* pEditorRoot ) const {
	StuffObjAttriFont* pAttriFont = NULL;
	StuffObjAttriTxtClr* pAttrTxtClr = NULL;

	//
	pAttriFont = new StuffObjAttriFont( m_uFontId );
	containerAttri.push_back( pAttriFont );
	//
	pAttrTxtClr = new StuffObjAttriTxtClr( m_clrTxt );
	containerAttri.push_back( pAttrTxtClr );
}

void CStuffObjTxtSeg::Accept( CDataExportJson* pDataExport ) const {
	if ( !pDataExport || !pDataExport->m_pPosObjForward || !pDataExport->m_pPosObjBackward ) {
		assert( FALSE );
		return;
	}
	unsigned int uPosCharBegin;
	unsigned int uPosCharEnd;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	TxtSegMetaData* pTxtSegMetaData = NULL;
	string_type strDataNeedExport;
	const FontObject* pFontObj = NULL;
	LOGFONT lFont;
	Json::Value nodeString;
	Json::Value nodeData;
	Json::Value nodeStringContent;
	unsigned int uFontIndex;
	unsigned int uColorIndex;
	
	if ( !IsInRange( pDataExport->m_pPosObjForward, pDataExport->m_pPosObjBackward, pDataExport->m_pEditorRoot ) )
		return;
	// get uPosCharBegin.
	if ( !_GetSelCharIndexBegin( pDataExport->m_pPosObjForward, uPosCharBegin, pDataExport->m_pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	// get uPosCharEnd
	if ( !_GetSelCharIndexEnd( pDataExport->m_pPosObjBackward, uPosCharEnd, pDataExport->m_pEditorRoot ) ) {
		assert( FALSE );
		return;
	}
	//
	if ( uPosCharBegin == uPosCharEnd )
		return;
	// get substr
	strDataNeedExport = m_strTxtData.substr( uPosCharBegin, ( uPosCharEnd - uPosCharBegin ) );
	// get pFontObj
	pFontObj = FONTDEPOSITORY_INSTANCE->GetFontObj( m_uFontId );
	CMemFuncPack mfpkReleaseFont( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, m_uFontId );
	pFontObj->GetLOGFONT( lFont );
	// fill nodeStuffObjTxtSeg
	nodeString["type"] = "string";
	// string
	FillTStringToJsonNode( nodeStringContent, strDataNeedExport.c_str() );
	nodeData[ "string" ] = nodeStringContent;
	// font
	pDataExport->pushbackFont( lFont, uFontIndex );
	nodeData[ "font" ] = uFontIndex;
	// color
	pDataExport->pushbackColor( m_clrTxt, uColorIndex );
	nodeData[ "txtcolor" ] = uColorIndex;
	//
	nodeString["data"] = nodeData;
	//
	Json::Value& aryDatas = pDataExport->GetDatasNode();
	aryDatas.append( nodeString );
}
