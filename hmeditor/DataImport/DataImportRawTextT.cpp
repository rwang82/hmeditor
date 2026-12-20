#include "stdafx.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "HMEditorMisc.h"
#include "FontDepository.h"
#include "StuffObjTxtSeg.h"
#include "StuffObjTab.h"
#include "StuffObjLineFeed.h"
#include "DataImportRawTextT.h"
#include "funcpack.h"
#include "memfuncpack.h"
#include <assert.h>
//
#define DIRT_FLAG_NONE (0x00000000)
#define DIRT_FLAG_SETPICKSTATE (0x00000001)
//
CDataImportRawTextT::CDataImportRawTextT( const string_type& tstrData, unsigned int uFontId, COLORREF txtClr, HMEditorRoot* pHMEditorRoot, BOOL bSetPickState )
: HMEditorDataImportBase( pHMEditorRoot )
, m_tstrData( tstrData )
, m_uFontId( uFontId )
, m_txtClr( txtClr )
, m_uFlag( bSetPickState ? DIRT_FLAG_SETPICKSTATE : DIRT_FLAG_NONE )
{
	assert( FONTDEPOSITORY_INSTANCE->HasFont( m_uFontId ) );
	FONTDEPOSITORY_INSTANCE->AddFontRef( m_uFontId );
}

CDataImportRawTextT::~CDataImportRawTextT() {
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( m_uFontId );
}

BOOL CDataImportRawTextT::CanImport2Editor() {
	return m_tstrData.length() > 0;
}

BOOL CDataImportRawTextT::DoImport2Editor( const PosObjBase* pPosObjInsert ) {
	if ( !pPosObjInsert ) {
		assert( FALSE );
		return FALSE;
	}
	std::deque< StuffObjBase* > containerStuffObjNew;
	StuffObjBase** aryStuffObj = NULL;
	unsigned int uStuffObjNewCount = 0;
	unsigned int uStuffObjId1st;
	unsigned int uStuffObjIdLast;
	BOOL bRes;

#ifdef _DEBUG
	DWORD dwTickBegin;
	DWORD dwTickEnd;
	TCHAR szMsg[ 200 ];

	dwTickBegin= ::GetTickCount();
#endif //_DEBUG

	// get containerStuffObjNew
	if ( !_RawData2MultiStuffObj( m_pEditorRoot, m_tstrData.c_str(), m_uFontId, m_txtClr, containerStuffObjNew ) )
		return FALSE;
	if ( containerStuffObjNew.size() == 0 )
		return FALSE;
#ifdef _DEBUG
	dwTickEnd = ::GetTickCount();
	_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("RawData2MultiStuffObj spend time:%dms "), dwTickEnd - dwTickBegin );
	::OutputDebugString( szMsg );
#endif //_DEBUG

	aryStuffObj = new StuffObjBase*[ containerStuffObjNew.size() ];
	CFuncPack fpkDelaryStuffObj( gfnDelArray< StuffObjBase* >, aryStuffObj );
	//
	uStuffObjNewCount = containerStuffObjNew.size();
	for ( unsigned int uIndex = 0; uIndex<uStuffObjNewCount; ++uIndex ) {
		aryStuffObj[ uIndex ] = containerStuffObjNew[ uIndex ];
	}
	uStuffObjId1st = containerStuffObjNew[ 0 ]->GetId();
	uStuffObjIdLast = containerStuffObjNew[ uStuffObjNewCount - 1 ]->GetId();
	//
	bRes = pPosObjInsert->InsertStuffObjs( m_pEditorRoot, aryStuffObj, uStuffObjNewCount );
	if ( bRes ) {
		if ( m_uFlag & DIRT_FLAG_SETPICKSTATE ) {
			SetPickState( m_pEditorRoot, uStuffObjId1st, uStuffObjIdLast );
		}
	}

	return bRes;
}

BOOL CDataImportRawTextT::_RawData2MultiStuffObj( HMEditorRoot* pEditorRoot, const TCHAR* szRawData, unsigned int uFontId, COLORREF txtClr, std::deque< StuffObjBase* >& containerStuffObjs ) {
	if ( !pEditorRoot || !szRawData || ( containerStuffObjs.size() != 0 ) ) {
		assert( FALSE );
		return FALSE;
	}
	const TCHAR* pPosStart = NULL;
	const TCHAR* pTxtDataStart = NULL;
	TCHAR* pStringDataNew = NULL;
	unsigned int uLenRawData = _tcslen( szRawData );
	unsigned int uLenStringData;
	HMEditorCanvas* pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	
	pTxtDataStart = szRawData;
	pPosStart = szRawData;
	while ( *pPosStart ) {
		if ( _IsStartWithLineFeedT( pPosStart, uLenRawData ) ) {
			if ( pPosStart > pTxtDataStart ) {
				uLenStringData = pPosStart - pTxtDataStart;
				pStringDataNew = new TCHAR[ uLenStringData + 1 ];
				CFuncPack fpkDelStringDataNew( gfnDelArray< TCHAR >, pStringDataNew );
				_tcsncpy( pStringDataNew, pTxtDataStart, uLenStringData );
				pStringDataNew[ uLenStringData ] = _T('\0');
				containerStuffObjs.push_back( new CStuffObjTxtSeg( pStringDataNew, uFontId, txtClr, pEditorCanvas ) );
			}
			containerStuffObjs.push_back( new CStuffObjLineFeed( pEditorCanvas, pEditorRoot->m_pEditorLayoutEngine ) );
			pTxtDataStart = pPosStart + 2;
			pPosStart += 2;
			uLenRawData -= 2;
			continue;
		} else if ( _IsStartWithTabT( pPosStart, uLenRawData ) ) {
			if ( pPosStart > pTxtDataStart ) {
				uLenStringData = pPosStart - pTxtDataStart;
				pStringDataNew = new TCHAR[ uLenStringData + 1 ];
				CFuncPack fpkDelStringDataNew( gfnDelArray< TCHAR >, pStringDataNew );
				_tcsncpy( pStringDataNew, pTxtDataStart, uLenStringData );
				pStringDataNew[ uLenStringData ] = _T('\0');
				containerStuffObjs.push_back( new CStuffObjTxtSeg( pStringDataNew, uFontId, txtClr, pEditorCanvas ) );
			}
			containerStuffObjs.push_back( new CStuffObjTab( uFontId, pEditorCanvas ) );
			pTxtDataStart = pPosStart + 1;
			pPosStart += 1;
			uLenRawData -= 1;
			continue;
		} 
		pPosStart += 1;
		uLenRawData -= 1;
	}

	assert( uLenRawData == 0 );
	if ( pPosStart > pTxtDataStart ) {
		uLenStringData = pPosStart - pTxtDataStart;
		pStringDataNew = new TCHAR[ uLenStringData + 1 ];
		CFuncPack fpkDelStringDataNew( gfnDelArray< TCHAR >, pStringDataNew );
		_tcsncpy( pStringDataNew, pTxtDataStart, uLenStringData );
		pStringDataNew[ uLenStringData ] = _T('\0');
		containerStuffObjs.push_back( new CStuffObjTxtSeg( pStringDataNew, uFontId, txtClr, pEditorCanvas ) );
		pTxtDataStart = pPosStart + uLenStringData;
	}

	return TRUE;
}

BOOL CDataImportRawTextT::_IsStartWithLineFeedT( const TCHAR* tszData, unsigned int uLenData ) {
#ifdef _UNICODE
	return _IsStartWithLineFeedW( tszData, uLenData );
#else
	return _IsStartWithLineFeedA( tszData, uLenData );
#endif //_UNICODE
}

BOOL CDataImportRawTextT::_IsStartWithTabT( const TCHAR* tszData, unsigned int uLenData ) {
#ifdef _UNICODE
	return _IsStartWithTabW( tszData, uLenData );
#else
	return _IsStartWithTabA( tszData, uLenData );
#endif //_UNICODE
}

BOOL CDataImportRawTextT::_IsStartWithLineFeedW( const WCHAR* wszData, unsigned int uLenData ) {
	if ( !wszData || ( uLenData == 0 ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( uLenData < 2 )
		return FALSE;
	const char* pBufStart = (const char*)wszData;

	return ( ( pBufStart[ 0 ] == 0x0d ) 
		&& ( pBufStart[ 1 ] == 0x00 ) 
		&& ( pBufStart[ 2 ] == 0x0a )
		&& ( pBufStart[ 3 ] == 0x00 ) );
}

BOOL CDataImportRawTextT::_IsStartWithTabW( const WCHAR* wszData, unsigned int uLenData ) {
	if ( !wszData || ( uLenData == 0 ) )
		return FALSE;
	const char* pBufStart = (const char*)wszData;

	return ( (pBufStart[ 0 ] == 0x09 ) && (pBufStart[ 1 ] == 0x00) );
}

BOOL CDataImportRawTextT::_IsStartWithLineFeedA( const char* szData, unsigned int uLenData ) {
	if ( !szData || ( uLenData == 0 ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( uLenData < 2 )
		return FALSE;
	const char* pBufStart = szData;

	return ( ( pBufStart[ 0 ] == 0x0d ) 
		&& ( pBufStart[ 1 ] == 0x0a ) );
}

BOOL CDataImportRawTextT::_IsStartWithTabA( const char* szData, unsigned int uLenData ) {
	if ( !szData || ( uLenData == 0 ) )
		return FALSE;
	const char* pBufStart = szData;

	return pBufStart[ 0 ] == 0x09;
}