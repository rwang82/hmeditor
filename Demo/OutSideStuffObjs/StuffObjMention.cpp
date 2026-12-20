#include "stdafx.h"
#include "StuffObjMention.h"
#include "HMEditorCanvas.h"
#include "HMEditorView.h"
#include "HMEditorRoot.h"
#include "HMEditorCfgParam.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorMisc.h"
#include "HMEditorCharConv.h"
#include "DataExportJson.h"
#include "../../hmeditor/DataImport/DataImportJson.h"
#include "FontDepository.h"
#include "MemFuncPack.h"
#include <assert.h>

// the Demo's text font (Demo.cpp): the font a rebuilt chip uses
extern unsigned int g_uFontIdUser;

#define MENTION_CLR_BK       RGB( 232, 241, 255 )
#define MENTION_CLR_FRAME    RGB( 160, 195, 240 )
#define MENTION_CLR_TXT      RGB( 25, 95, 200 )
#define MENTION_DRAW_FORMAT  ( DT_SINGLELINE | DT_NOPREFIX | DT_VCENTER | DT_CENTER )

fnMentionClicked CStuffObjMention::s_pfnClicked = NULL;
void* CStuffObjMention::s_pClickParam = NULL;

CStuffObjMention::CStuffObjMention( const string_type& strNickname, unsigned int uUserId, unsigned int uFontId, HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale )
: m_uUserId( uUserId )
, m_uFontIdBase( uFontId )
, m_pEditorCanvas( pEditorCanvas )
, m_uTextW( 0 )
, m_uTextH( 0 )
, m_uLengthCur( 0 )
, m_uZoomScaleCur( uZoomScale )
, m_bSelected( FALSE )
, m_bLBtnDown( FALSE ) {
	m_strNickname = _T( "@" );
	m_strNickname += strNickname;
	_Measure( m_uFontIdBase );
}

CStuffObjMention::~CStuffObjMention() {
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( m_uFontIdBase );
}

// the text extent with the given font, measured on the canvas the way the
// TxtSeg measures its characters (the canvas font is restored afterwards)
void CStuffObjMention::_Measure( unsigned int uFontId ) {
	RECT rcCalc;
	unsigned int uFontIdOld = 0;

	if ( !m_pEditorCanvas )
		return;
	uFontIdOld = m_pEditorCanvas->GetCurFontId();
	FONTDEPOSITORY_INSTANCE->AddFontRef( uFontIdOld );
	CMemFuncPack mfpkReleaseFontIdOld( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdOld );
	CMemFuncPack mfpkSetFontOld( m_pEditorCanvas, &HMEditorCanvas::SetFont, uFontIdOld );
	if ( !m_pEditorCanvas->SetFont( uFontId ) )
		return;
	::SetRect( &rcCalc, 0, 0, 0, 0 );
	m_pEditorCanvas->DrawText( m_strNickname.c_str(), (int)m_strNickname.length(), &rcCalc, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX );
	m_uTextW = rcCalc.right - rcCalc.left;
	m_uTextH = rcCalc.bottom - rcCalc.top;
}

unsigned int CStuffObjMention::GetHeight() {
	unsigned int uPadY = MENTION_PAD_Y * m_uZoomScaleCur / ZOOMSCALE_RAW;
	return max( 1, m_uTextH + 2 * ( uPadY + MENTION_FRAME ) );
}

unsigned int CStuffObjMention::GetLength() {
	unsigned int uPadX = _GetPad();
	if ( m_uLengthCur == 0 )
		return m_uTextW + 2 * ( uPadX + MENTION_FRAME );
	return m_uLengthCur;
}

BOOL CStuffObjMention::CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const {
	CStuffObjMention* pClone = NULL;
	string_type strNickname;

	if ( !pPosObjBegin || !pPosObjEnd || !pEditorRoot || !ppStuffObjClone )
		return FALSE;
	if ( !IsInRange( pPosObjBegin, pPosObjEnd, pEditorRoot ) )
		return FALSE;
	// the clone takes its own reference on the font
	FONTDEPOSITORY_INSTANCE->AddFontRef( m_uFontIdBase );
	strNickname = m_strNickname.substr( 1 );   // without the leading "@"
	pClone = new CStuffObjMention( strNickname, m_uUserId, m_uFontIdBase, m_pEditorCanvas, m_uZoomScaleCur );
	*ppStuffObjClone = pClone;
	return TRUE;
}

void CStuffObjMention::Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View ) {
	RECT rcInCanvas;
	RECT rcText;
	COLORREF clrBk;
	COLORREF clrFrame;
	COLORREF clrTxt;
	COLORREF clrBkOld;
	COLORREF clrTxtOld;
	unsigned int uFontIdZoom = 0;
	unsigned int uFontIdOld = 0;
	unsigned int uPadX = 0;
	unsigned int uPadY = 0;

	if ( !pEditorRoot || !pEditorCanvas || ( m_containerSLInfo.size() != 1 ) )
		return;
	if ( !_GetRect( pEditorRoot->m_pEditorLayoutEngine, m_containerSLInfo[ 0 ], rcInCanvas ) )
		return;
	if ( !CreateZoomScaledFontId( pEditorRoot, m_uFontIdBase, uFontIdZoom ) )
		return;
	CMemFuncPack mfpkReleaseFontId( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdZoom );
	clrBk = m_bSelected ? pEditorRoot->m_pEditorCfgParam->GetClrTxtSelBk() : MENTION_CLR_BK;
	clrFrame = m_bSelected ? clrBk : MENTION_CLR_FRAME;
	clrTxt = m_bSelected ? pEditorRoot->m_pEditorCfgParam->GetClrTxtSel() : MENTION_CLR_TXT;
	pEditorCanvas->FillRect( rcInCanvas, clrBk, bUpdate2View );
	pEditorCanvas->DrawRectFrame( rcInCanvas, clrFrame, bUpdate2View );

	// the text box: inside the frame, horizontally padded, vertically centred
	uPadX = _GetPad();
	uPadY = MENTION_PAD_Y * m_uZoomScaleCur / ZOOMSCALE_RAW;
	rcText.left = rcInCanvas.left + uPadX + MENTION_FRAME;
	rcText.right = rcText.left + m_uTextW;
	rcText.top = rcInCanvas.top + ( ( rcInCanvas.bottom - rcInCanvas.top ) - m_uTextH ) / 2;
	rcText.bottom = rcText.top + m_uTextH;

	uFontIdOld = pEditorCanvas->GetCurFontId();
	FONTDEPOSITORY_INSTANCE->AddFontRef( uFontIdOld );
	CMemFuncPack mfpkReleaseFontIdOld( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdOld );
	CMemFuncPack mfpkSetFontOld( pEditorCanvas, &HMEditorCanvas::SetFont, uFontIdOld );
	if ( !pEditorCanvas->SetFont( uFontIdZoom ) )
		return;
	// the canvas DC paints text opaquely: keep the chip colour under the glyphs
	clrBkOld = pEditorCanvas->SetBkColor( clrBk );
	clrTxtOld = pEditorCanvas->SetTextColor( clrTxt );
	pEditorCanvas->DrawText( m_strNickname.c_str(), (int)m_strNickname.length(), &rcText, MENTION_DRAW_FORMAT, bUpdate2View );
	pEditorCanvas->SetTextColor( clrTxtOld );
	pEditorCanvas->SetBkColor( clrBkOld );
}

// export: {"type":"mention","data":{"nickname":...,"id":...}} - only when the
// export range covers the chip (the built-ins check IsInRange the same way)
void CStuffObjMention::Accept( CDataExportJson* pDataExport ) const {
	Json::Value nodeMention;
	Json::Value nodeData;
	Json::Value valNickname;

	if ( !pDataExport || !pDataExport->m_pPosObjForward || !pDataExport->m_pPosObjBackward )
		return;
	if ( !IsInRange( pDataExport->m_pPosObjForward, pDataExport->m_pPosObjBackward, pDataExport->m_pEditorRoot ) )
		return;
	FillTStringToJsonNode( valNickname, m_strNickname.c_str() + 1 );   // without the leading "@"
	nodeData[ "nickname" ] = valNickname;
	nodeData[ "id" ] = m_uUserId;
	nodeMention[ "type" ] = "mention";
	nodeMention[ "data" ] = nodeData;
	pDataExport->GetDatasNode().append( nodeMention );
}

// import: the factory the host registers for "mention" on every editor that
// may receive such JSON; it reads the data node the way the built-ins do
BOOL CStuffObjMention::CreateMention( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson ) {
	const Json::Value* pjsonData = NULL;
	std::basic_string< TCHAR > strNickname;
	std::string utf8Nickname;
	unsigned int uUserId = 0;

	if ( !valData.isObject() || !ppStuffObjNew || !pDataImportJson )
		return FALSE;
	if ( !valData[ "type" ].isString() || ( valData[ "type" ].asString() != "mention" ) )
		return FALSE;
	pjsonData = &valData[ "data" ];
	if ( !pjsonData->isObject() || !( *pjsonData )[ "nickname" ].isString() || !( *pjsonData )[ "id" ].isUInt() )
		return FALSE;
	// the host picks the font a rebuilt chip uses (here: the Demo's text font)
	utf8Nickname = ( *pjsonData )[ "nickname" ].asString();
	CHMUTF82T convNickname( utf8Nickname.c_str() );
	strNickname = convNickname;
	uUserId = ( *pjsonData )[ "id" ].asUInt();
	// the rebuilt chip takes over one font reference (the TxtSeg convention)
	FONTDEPOSITORY_INSTANCE->AddFontRef( g_uFontIdUser );
	*ppStuffObjNew = new CStuffObjMention( strNickname, uUserId, g_uFontIdUser, pDataImportJson->GetHMEditorRoot()->m_pEditorView->GetCanvas() );
	return TRUE;
}

void CStuffObjMention::_DeleteLocationMetaData( void* pMetaData ) {
	// the chip allocates no per-line metadata
}

BOOL CStuffObjMention::_CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData ) {
	unsigned int uWidth = GetLength();

	// whole or nothing: through _IsNeedNewCanvasLine the dance moves the chip
	// to a new line before calling this, so here it either fits or the line
	// is fresh; a chip wider than a fresh line takes the line (clipped)
	m_uLengthCur = ( uWidth <= uSpaceOffer ) ? uWidth : uSpaceOffer;
	uSpaceEat = m_uLengthCur;
	*ppMetaData = NULL;
	return TRUE;
}

void CStuffObjMention::_MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged ) {
	// IsInRange is the exported containment test (HMEditorData::GetStuffObjIndex,
	// which the DLL-internal objects use for this, is not exported)
	if ( !IsInRange( pPosObjForward, pPosObjBackward, pEditorRoot ) ) {
		_ClearPickDistrict();
		return;
	}
	bStateChanged = m_bSelected ? FALSE : TRUE;
	m_bSelected = TRUE;
}

void CStuffObjMention::_ClearPickDistrict() {
	m_bSelected = FALSE;
}

void CStuffObjMention::_SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot ) {
	unsigned int uFontIdZoom = 0;

	if ( uZoomScale == m_uZoomScaleCur )
		return;
	m_uZoomScaleCur = uZoomScale;
	// re-measure with the font the editor zoom produces (the measure itself
	// restores the canvas font); a failing font creation keeps the old extent
	if ( pEditorRoot && CreateZoomScaledFontId( pEditorRoot, m_uFontIdBase, uFontIdZoom ) ) {
		CMemFuncPack mfpkReleaseFontId( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdZoom );
		_Measure( uFontIdZoom );
	}
}

void CStuffObjMention::_SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot ) {
	// a chip keeps its own look: text attributes do not apply
}

void CStuffObjMention::_ReleaseSpace() {
	StuffObjBase::_ReleaseSpace();
	m_uLengthCur = 0;
	m_bSelected = FALSE;
}

BOOL CStuffObjMention::_IsNeedMoreSpace( unsigned int& uSpaceNeed ) {
	if ( m_uLengthCur == 0 ) {
		uSpaceNeed = GetLength();
		return TRUE;
	}
	return FALSE;
}

BOOL CStuffObjMention::_IsPointInside( HMEditorRoot* pEditorRoot, const POINT& ptInClient ) {
	POINT ptInCanvas;
	RECT rcInCanvas;
	RECT rcViewInWnd;
	HMEditorCanvas* pEditorCanvas = NULL;

	if ( m_containerSLInfo.size() != 1 )
		return FALSE;
	pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
	if ( !::PtInRect( &rcViewInWnd, ptInClient ) )
		return FALSE;
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return FALSE;
	if ( !_GetRect( pEditorRoot->m_pEditorLayoutEngine, m_containerSLInfo[ 0 ], rcInCanvas ) )
		return FALSE;
	return ::PtInRect( &rcInCanvas, ptInCanvas );
}

void CStuffObjMention::_OnWndMsg( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot ) {
	POINT ptInClient;
	BOOL bInside = FALSE;

	if ( !pWndMsg || !pEditorRoot )
		return;
	ptInClient.x = GET_X_LPARAM( pWndMsg->m_lParam );
	ptInClient.y = GET_Y_LPARAM( pWndMsg->m_lParam );
	switch ( pWndMsg->m_message ) {
	case WM_LBUTTONDOWN:
		m_bLBtnDown = _IsPointInside( pEditorRoot, ptInClient );
		break;
	case WM_LBUTTONUP:
		bInside = _IsPointInside( pEditorRoot, ptInClient );
		if ( m_bLBtnDown && bInside && s_pfnClicked )
			s_pfnClicked( m_uUserId, s_pClickParam );
		m_bLBtnDown = FALSE;
		break;
	default:
		break;
	}
}
