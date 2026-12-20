#include "stdafx.h"
#include "HMEditorMisc.h"
#include "HMEditorCanvas.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorData.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorPickEngine.h"
#include "HMEditorDefs.h"
#include "HMEditorCharConv.h"
#include "HMEditorController.h"
#include "HMEditorCfgParam.h"
#include "CmdDeletePickedObjs.h"
#include "FontDepository.h"
#include "PositionObj.h"
#include "DataExportJson.h"
#include "DataImportRawTextT.h"
#include "StuffObjTxtSeg.h"
#include "StuffObjTab.h"
#include "StuffObjPicGif.h"
#include "StuffObjPicGdiplus.h"
#include "StuffObjLineFeed.h"
#include "StuffObjAttriFont.h"
#include "StuffObjAttriTxtClr.h"
#include "ClipBoardDataImportBuilderJson.h"
#include "ClipBoardDataImportBuilderUnicodeText.h"
#include "ClipBoardDataImportBuilderHBITMAP.h"
#include "ClipBoardPasteEngine.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include "tchar.h"
#include <assert.h>
#include <map>

#ifndef DEFAULT_CARET_HEIGHT
#define DEFAULT_CARET_HEIGHT (16)
#endif //DEFAULT_CARET_HEIGHT

// modifier-key override table for the regression harness (see
// HMEditorSetKeyStateOverride): 1 = forced down, 0 = forced up, no entry = ask the OS
static std::map< int, int > s_mapKeyStateOverride;

SHORT GetAsyncKeyStateOverride( int nVirtKey ) {
	std::map< int, int >::iterator itOverride = s_mapKeyStateOverride.find( nVirtKey );
	if ( itOverride != s_mapKeyStateOverride.end() )
		return itOverride->second ? (SHORT)0x8000 : (SHORT)0;
	return ::GetAsyncKeyState( nVirtKey );
}

void HMEditorSetKeyStateOverride( int nVirtKey, int nState ) {
	if ( nState < 0 )
		s_mapKeyStateOverride.erase( nVirtKey );
	else
		s_mapKeyStateOverride[ nVirtKey ] = nState;
}

unsigned int GetCanvasFontCellHeight( HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale ) {
	unsigned int uCurCanvasFontId = 0;
	const FontObject* pFontObj = NULL;
	unsigned int uCaretHeightInCanvas;
	LOGFONT lFont;
	unsigned int uLeadHeight;

	uCurCanvasFontId = pEditorCanvas->GetCurFontId();
	pFontObj = FONTDEPOSITORY_INSTANCE->GetFontObj( uCurCanvasFontId );
	CMemFuncPack mfpkReleaseFont( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uCurCanvasFontId );
	if ( !pFontObj ) {
		uCaretHeightInCanvas = DEFAULT_CARET_HEIGHT;
	} else {
		pFontObj->GetLOGFONT( lFont );
		if ( lFont.lfHeight == 0 ) {
			uCaretHeightInCanvas = DEFAULT_CARET_HEIGHT;
		} else if ( lFont.lfHeight > 0 ) { 
			uCaretHeightInCanvas = lFont.lfHeight;
		} else if ( lFont.lfHeight < 0 ) {
			if ( !GetInternalAndExternalLeadingOfLogFont( lFont, uLeadHeight ) ) {
				uLeadHeight = 0;
			}
			uCaretHeightInCanvas = -lFont.lfHeight + uLeadHeight;
		} else {
			assert( FALSE );
			uCaretHeightInCanvas = DEFAULT_CARET_HEIGHT;
		}
	}
	
	return uCaretHeightInCanvas * uZoomScale / ZOOMSCALE_RAW;
}

void LOWERCASE( TCHAR* pSrc ) {
	if ( !pSrc ) return;
	unsigned int uCount;

	uCount = _tcslen( pSrc );
	for ( unsigned int uIndex = 0; uIndex<uCount; ++uIndex ) {
		if ( pSrc[ uIndex ] >= 'A' && pSrc[ uIndex ] <= 'Z' )
			pSrc[ uIndex ] -= ('A' - 'a'); 
	}
}

int _tcscmp_i( const TCHAR* lhv, const TCHAR* rhv ) {
	if ( !lhv || !rhv ) return -1;
	TCHAR* plhvLCBuf = NULL; // LC - Lower case
	TCHAR* prhvLCBuf = NULL; // LC - Lower case
	unsigned int ulhvLen;
	unsigned int urhvLen;
	
	ulhvLen = _tcslen( lhv );
	urhvLen = _tcslen( rhv );
	if ( ulhvLen != urhvLen ) return -1;
	// init plhvLCBuf and prhvLCBuf buffer.
	plhvLCBuf = new TCHAR[ ulhvLen + 1 ];
	CFuncPack fpkDellhvLCBuf( gfnDelArray<TCHAR>, plhvLCBuf );
	memset( plhvLCBuf, 0, (ulhvLen + 1)*sizeof(TCHAR) );
	_tcscpy( plhvLCBuf, lhv );
	prhvLCBuf = new TCHAR[ urhvLen + 1 ];
	CFuncPack fpkDelrhvLCBuf( gfnDelArray<TCHAR>, prhvLCBuf );
	memset( prhvLCBuf, 0, (urhvLen + 1)*sizeof(TCHAR) );
	_tcscpy( prhvLCBuf, rhv );
	// do lower case operation.
	LOWERCASE( plhvLCBuf );
	LOWERCASE( prhvLCBuf );
	
	return _tcscmp( plhvLCBuf, prhvLCBuf );
}

BOOL IsDirectory( const std::basic_string< TCHAR >& tstrDirPath ) {
	if ( _taccess( tstrDirPath.c_str(), 0 ) != 0 ) 
		return FALSE;
	DWORD dwAttr = GetFileAttributes( tstrDirPath.c_str() );
	if ( dwAttr == 0xFFFFFFFF )
		return FALSE;
	else if( dwAttr & FILE_ATTRIBUTE_DIRECTORY )
		return TRUE;
		
	return FALSE;
}

BOOL IsGifFile( const std::basic_string< TCHAR >& tstrFilePath ) {
	BOOL bGifFile = FALSE;
	FILE* hFile = _tfopen( tstrFilePath.c_str(), _T("rb"));
	if (hFile)
	{
		CHAR szGifHear[7] = { 0 };
		DWORD dwRead = fread(szGifHear, 1, 6, hFile);
		if (dwRead == 6
			&&
			(strcmp(szGifHear, "GIF87a") == 0
			||
			strcmp(szGifHear, "GIF89a") == 0))
		{
			bGifFile = TRUE;
		}
		fclose(hFile);
	}

	return bGifFile;
}

BOOL IsSameFont( const LOGFONT& lhvlFont, const LOGFONT& rhvlFont ) {
	return ( lhvlFont.lfCharSet == rhvlFont.lfCharSet )
		&& ( lhvlFont.lfClipPrecision == rhvlFont.lfClipPrecision )
		&& ( lhvlFont.lfEscapement == rhvlFont.lfEscapement )
		&& ( _tcscmp( lhvlFont.lfFaceName, rhvlFont.lfFaceName ) == 0 )
		&& ( lhvlFont.lfHeight == rhvlFont.lfHeight )
		&& ( lhvlFont.lfItalic == rhvlFont.lfItalic )
		&& ( lhvlFont.lfOrientation == rhvlFont.lfOrientation )
		&& ( lhvlFont.lfOutPrecision == rhvlFont.lfOutPrecision )
		&& ( lhvlFont.lfPitchAndFamily == rhvlFont.lfPitchAndFamily )
		&& ( lhvlFont.lfQuality == rhvlFont.lfQuality )
		&& ( lhvlFont.lfStrikeOut == rhvlFont.lfStrikeOut )
		&& ( lhvlFont.lfUnderline == rhvlFont.lfUnderline )
		&& ( lhvlFont.lfWeight == rhvlFont.lfWeight )
		&& ( lhvlFont.lfWidth == rhvlFont.lfWidth );
}

unsigned int GetDeskTopDCYPPI() {
	HWND hWndDeskTop;
	HDC hDCDeskTop;

	hWndDeskTop = ::GetDesktopWindow();
	hDCDeskTop = ::GetDC( hWndDeskTop );
	CFuncPack fpkReleaseDC( ::ReleaseDC, hWndDeskTop, hDCDeskTop );

	return ::GetDeviceCaps( hDCDeskTop, LOGPIXELSY );
}

BOOL CalcInternalAndExternalLeadingOfFont( HFONT hFont, unsigned int& uLeadHeight ) {
	HWND hWndDesktop;
	HDC hDCDesktop;
	HDC hMemDC;
	HFONT hFontOld;
	TEXTMETRIC txtMetric;
	BOOL bOK = FALSE;
	unsigned int uLead;

	hWndDesktop = ::GetDesktopWindow();
	hDCDesktop = ::GetDC( hWndDesktop );
	hMemDC = ::CreateCompatibleDC( hDCDesktop );
	hFontOld = (HFONT)::SelectObject( hMemDC, hFont );

	bOK = ::GetTextMetrics( hMemDC, &txtMetric );
	if ( bOK ) {
		uLead = txtMetric.tmInternalLeading + txtMetric.tmExternalLeading;
	} else {
		uLead = 0;
	}

	::SelectObject( hMemDC, hFontOld );
	::DeleteDC( hMemDC );
	::ReleaseDC( hWndDesktop, hDCDesktop );

	uLeadHeight = uLead;
	return TRUE;
}

unsigned int GetPTHeightFromLogFont( const LOGFONT& lFont ) {
	//lead : InternalLeading + ExternalLeading
	static int s_uYPPI = GetDeskTopDCYPPI();
	unsigned int uCharHeight;
	unsigned int uPointSize;
		
	// calculate uChatHeight;
	if ( lFont.lfHeight < 0 ) {
		uCharHeight = -lFont.lfHeight;
	} else {
		unsigned int uLeadHeight;
		
		if ( !GetInternalAndExternalLeadingOfLogFont( lFont, uLeadHeight ) ) 
			uLeadHeight = 0;
		//
		if ( lFont.lfHeight > uLeadHeight ) {
			uCharHeight = lFont.lfHeight - uLeadHeight;
		} else {
			assert( FALSE );
			uCharHeight = lFont.lfHeight;
		}
	}

	//
	uPointSize = MulDiv( uCharHeight, 72, s_uYPPI );
	return uPointSize;
}

#define LOGFONT_MEMBER_LESS( val ) \
	if ( lhvLogFont.val != rhvLogFont.val ) \
	return lhvLogFont.val < rhvLogFont.val;
static bool operator < ( const LOGFONT& lhvLogFont, const LOGFONT rhvLogFont ) {
	LOGFONT_MEMBER_LESS( lfHeight );
	LOGFONT_MEMBER_LESS( lfWidth );
	LOGFONT_MEMBER_LESS( lfEscapement );
	LOGFONT_MEMBER_LESS( lfOrientation );
	LOGFONT_MEMBER_LESS( lfWeight );
	LOGFONT_MEMBER_LESS( lfItalic );
	LOGFONT_MEMBER_LESS( lfUnderline );
	LOGFONT_MEMBER_LESS( lfStrikeOut );
	LOGFONT_MEMBER_LESS( lfCharSet );
	LOGFONT_MEMBER_LESS( lfOutPrecision );
	LOGFONT_MEMBER_LESS( lfClipPrecision );
	LOGFONT_MEMBER_LESS( lfQuality );
	LOGFONT_MEMBER_LESS( lfPitchAndFamily );

	return _tcscmp( lhvLogFont.lfFaceName, rhvLogFont.lfFaceName ) < 0;
}

BOOL GetInternalAndExternalLeadingOfLogFont( const LOGFONT& lFont, unsigned int& uLeadHeight ) {
	typedef unsigned int leadheight_type;
	typedef std::map< LOGFONT, leadheight_type > map_lfont2lh_type;
	static map_lfont2lh_type s_mapLFont2LH;
	map_lfont2lh_type::iterator itLFont2LH;
	HFONT hFont;
	
	itLFont2LH = s_mapLFont2LH.find( lFont );
	if ( itLFont2LH != s_mapLFont2LH.end() ) {
		uLeadHeight = itLFont2LH->second;
		return TRUE;
	}
	
	// calculate uLeadHeight;
	hFont = ::CreateFontIndirect( &lFont );
	if ( !CalcInternalAndExternalLeadingOfFont( hFont, uLeadHeight ) ) {
		assert( FALSE );
		uLeadHeight = 0;
	}
	::DeleteObject( hFont );
	//
	s_mapLFont2LH[ lFont ] = uLeadHeight;
	return TRUE;
}

BOOL GetPosObjHitTestFont( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObj, unsigned int& uFontIdHit ) {
	if ( !pEditorRoot )
		return FALSE;
	HMEditorCanvas* pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	unsigned int uStuffObjIndex = 0;
	unsigned int uStuffObjCount;
	StuffObjBase* pStuffObjHit = NULL;
	StuffObjBase::stuffobjattri_container_type containerAttri;
	StuffObjBase::stuffobjattri_container_type::iterator itAttri, iendAttri;
	StuffObjAttriFont* pAttriFont = NULL;

	if ( !pPosObj ) {
		uFontIdHit = pEditorCanvas->GetCurFontId();
	} else {
		if ( !pPosObj->HitTest( uStuffObjIndex, pEditorRoot ) ) 
			uFontIdHit = pEditorCanvas->GetCurFontId();
		else {
			uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
			if ( uStuffObjIndex >= uStuffObjCount )
				uFontIdHit = pEditorCanvas->GetCurFontId();
			else {
				pStuffObjHit = pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndex );
				if ( !pStuffObjHit ) {
					assert( FALSE );
					uFontIdHit = pEditorCanvas->GetCurFontId();
				} else {
					pStuffObjHit->GetAttributes( containerAttri, pEditorRoot );
					iendAttri = containerAttri.end();
					for ( itAttri = containerAttri.begin(); itAttri!=iendAttri; ++itAttri ) {
						if ( (*itAttri)->GetType() == STUFFOBJATTRIBUTETYPE_FONT ) {
							pAttriFont = (StuffObjAttriFont* )(*itAttri);
							uFontIdHit = pAttriFont->GetFontId();
							break;
						}
					}
					if ( itAttri == iendAttri )
						uFontIdHit = pEditorCanvas->GetCurFontId();
				}
			}
		}
	}

	FONTDEPOSITORY_INSTANCE->AddFontRef( uFontIdHit );
	return TRUE;
}

BOOL GetPosObjHitTestTextColor( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObj, COLORREF& txtClr ) {
	if ( !pEditorRoot )
		return FALSE;
	HMEditorCanvas* pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	unsigned int uStuffObjIndex = 0;
	unsigned int uStuffObjCount;
	StuffObjBase* pStuffObjHit = NULL;
	StuffObjBase::stuffobjattri_container_type containerAttri;
	StuffObjBase::stuffobjattri_container_type::iterator itAttri, iendAttri;
	StuffObjAttriTxtClr* pAttriColor = NULL;

	if ( !pPosObj ) {
		txtClr = pEditorCanvas->GetTextColor();
	} else {
		if ( pPosObj->HitTest( uStuffObjIndex, pEditorRoot ) ) 
			txtClr = pEditorCanvas->GetTextColor();
		else {
			uStuffObjCount = pEditorRoot->m_pEditorData->GetStuffObjCount();
			if ( uStuffObjIndex >= uStuffObjCount )
				txtClr = pEditorCanvas->GetTextColor();
			else {
				pStuffObjHit = pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndex );
				if ( !pStuffObjHit ) {
					assert( FALSE );
					txtClr = pEditorCanvas->GetTextColor();
				} else {
					pStuffObjHit->GetAttributes( containerAttri, pEditorRoot );
					iendAttri = containerAttri.end();
					for ( itAttri = containerAttri.begin(); itAttri!=iendAttri; ++itAttri ) {
						if ( (*itAttri)->GetType() == STUFFOBJATTRIBUTETYPE_TEXT_COLOR ) {
							pAttriColor = (StuffObjAttriTxtClr* )(*itAttri);
							txtClr = pAttriColor->GetColor();
							break;
						}
					}
					if ( itAttri == iendAttri )
						txtClr = pEditorCanvas->GetTextColor();
				}
			}
		}
	}

	return TRUE;
}

BOOL GetCurCaretHitTestTextColor( HMEditorRoot* pEditorRoot, COLORREF& txtClr ) {
	if ( !pEditorRoot )
		return FALSE;
	CaretObjBase* pCurCaretObj = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	PosObjBase* pCurPosObj = NULL;

	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	pCurCaretObj = pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
	// get uCurFontId.
	if ( !pCurCaretObj ) {
		txtClr = pEditorCanvas->GetTextColor();
	} else {
		pCurPosObj = pCurCaretObj->CreatePosObj();
		if ( !pCurPosObj )
			txtClr = pEditorCanvas->GetTextColor();
		else {
			CFuncPack fpkDelCurPosObj( gfnDelAnyObj< PosObjBase >, pCurPosObj );
			if ( !GetPosObjHitTestTextColor( pEditorRoot, pCurPosObj, txtClr ) )
				txtClr = pEditorCanvas->GetTextColor();
		}
	}

	return TRUE;
}

BOOL GetCurCaretHitTestFont( HMEditorRoot* pEditorRoot, unsigned int& uFontIdHit ) {
	if ( !pEditorRoot )
		return FALSE;
	CaretObjBase* pCurCaretObj = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	PosObjBase* pCurPosObj = NULL;
	
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	pCurCaretObj = pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
	// get uCurFontId.
	if ( !pCurCaretObj ) {
		uFontIdHit = pEditorCanvas->GetCurFontId();
	} else {
		pCurPosObj = pCurCaretObj->CreatePosObj();
		if ( !pCurPosObj )
			uFontIdHit = pEditorCanvas->GetCurFontId();
		else {
			CFuncPack fpkDelCurPosObj( gfnDelAnyObj< PosObjBase >, pCurPosObj );
			if ( !GetPosObjHitTestFont( pEditorRoot, pCurPosObj, uFontIdHit ) )
				uFontIdHit = pEditorCanvas->GetCurFontId();
			else {
				// if call GetPosObjHitTestFont success, uFontIdHit will add reference automatic. so need call ReleaseFontRef 1 time.
				FONTDEPOSITORY_INSTANCE->ReleaseFontRef( uFontIdHit );
			}
		}
	}
	
	FONTDEPOSITORY_INSTANCE->AddFontRef( uFontIdHit );
	return TRUE;
}

BOOL GetClipboardTextA( std::string& strData ) {
	LPSTR lpstr = NULL;
	HANDLE hData;
	
	hData = GetClipboardData( CF_TEXT );
	if ( !hData )
		return FALSE;
	CFuncPack fpkGlobalUnlock( ::GlobalUnlock, hData );
	// get tstrData
	lpstr = (LPSTR)GlobalLock( hData ); 
	if ( !lpstr ) {
		return FALSE;   // GlobalLock can fail (data invalidated by another process)
	}
	//
	strData = lpstr;
	return TRUE;
}

BOOL GetClipboardTextW( std::basic_string< WCHAR >& wstrData ) {
	LPWSTR lpwstr = NULL;
	HGLOBAL hData;

	hData = GetClipboardData( CF_UNICODETEXT );
	if ( !hData ) {
		DWORD dwLastErr;

		dwLastErr = GetLastError();
		return FALSE;
	}
	CFuncPack fpkGlobalUnlock( ::GlobalUnlock, hData );
	// get tstrData
	lpwstr = (LPWSTR)GlobalLock( hData ); 
	if ( !lpwstr ) {
		return FALSE;   // GlobalLock can fail (data invalidated by another process)
	}
	//
	wstrData = lpwstr;
	return TRUE;
}

BOOL SetClipboardTextT( const std::basic_string< TCHAR >& tstrData ) {
	HGLOBAL hglbCopy;
	LPTSTR lptStrCopy = NULL;
	unsigned int uBufSize = 0;

	//
	uBufSize = ( tstrData.length() + 1 )*sizeof( TCHAR );
	hglbCopy = GlobalAlloc( GMEM_MOVEABLE, uBufSize );
	if ( !hglbCopy )
		return FALSE;
	lptStrCopy = (LPTSTR)::GlobalLock( hglbCopy ); 
	memset( lptStrCopy, 0, uBufSize );
	_tcscpy( lptStrCopy, tstrData.c_str() );
	lptStrCopy[ tstrData.length() ] = _T('\0');
	::GlobalUnlock( hglbCopy );
	//
	::SetClipboardData( CF_UNICODETEXT, hglbCopy );
	return TRUE;
}

BOOL ExportDataJson( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, std::string& strDataExportJson ) {
	if ( !pEditorRoot || !pPosObjBegin || !pPosObjEnd ) {
		assert( FALSE );
		return FALSE;
	}
	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	unsigned int uStuffObjIndexForwardHit;
	unsigned int uStuffObjIndexBackwardHit;
	HMEditorData::stuffobj_container_type containerStuffObjNeedExportData;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;

	if ( pPosObjBegin->IsLessEqual( pPosObjEnd, pEditorRoot ) ) {
		pPosObjForward = pPosObjBegin;
		pPosObjBackward = pPosObjEnd;
	} else {
		pPosObjForward = pPosObjEnd;
		pPosObjBackward = pPosObjBegin;
	}
	//
	if ( !pPosObjForward->HitTest( uStuffObjIndexForwardHit, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !pPosObjBackward->HitTest( uStuffObjIndexBackwardHit, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( uStuffObjIndexForwardHit > uStuffObjIndexBackwardHit ) {
		assert( FALSE );
		return FALSE;
	}
	// get containerStuffObjNeedExportData
	if ( !pEditorRoot->m_pEditorData->GetStuffObjs( uStuffObjIndexForwardHit, ( uStuffObjIndexBackwardHit - uStuffObjIndexForwardHit + 1 ), containerStuffObjNeedExportData ) ) {
		assert( FALSE );
		return FALSE;
	}
	// export data to Json.
	CDataExportJson dataExportJson( pPosObjBegin, pPosObjEnd, pEditorRoot );
	iendStuffObj = containerStuffObjNeedExportData.end();
	for ( itStuffObj = containerStuffObjNeedExportData.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		dataExportJson.Visit( *itStuffObj );
	}
	
	//
	dataExportJson.ToString( strDataExportJson );
	
	return TRUE;
}

BOOL GetImagePathFromDataExport( const Json::Value& valRootDataExportJson, unsigned int uIndexImage, std::basic_string< TCHAR >& tstrImagePath ) {
	Json::Value jsonValTmp;
	std::string strType;
	std::string utf8strFilePath;
	unsigned int uImageIndexCalc = 0;
	
	uImageIndexCalc = 0;
	const Json::Value& aryValDatas = valRootDataExportJson[ DATAEXPORTJSON_SECTION_DATAS ];
	for ( unsigned int uIndex = 0; uIndex < aryValDatas.size(); ++uIndex ) {
		jsonValTmp = aryValDatas[ uIndex ];
		strType = jsonValTmp[ "type" ].asString();
		if ( strcmp( strType.c_str(), "image" ) != 0 ) 
			continue;
		if ( uImageIndexCalc == uIndexImage ) {
			Json::Value& jsonValData = jsonValTmp["data"];
			utf8strFilePath = jsonValData["filepath"].asString();
			CHMUTF82T conv( utf8strFilePath.c_str() );
			tstrImagePath = conv;
			return TRUE;
		}
		++uImageIndexCalc;
	}

	return FALSE;
}

BOOL GetPureTextFromDataExport( const Json::Value& valRootDataExportJson, std::basic_string< TCHAR >& tstrData ) {
	Json::Value jsonValTmp;
	std::string strType;
	std::string strContentUTF8;
	std::basic_string< TCHAR > strContentUnicode;

	const Json::Value& aryValDatas = valRootDataExportJson[ DATAEXPORTJSON_SECTION_DATAS ];
	tstrData = _T("");
	for ( unsigned int uIndex = 0; uIndex < aryValDatas.size(); ++uIndex ) {
		jsonValTmp = aryValDatas[ uIndex ];
		strType = jsonValTmp[ "type" ].asString();
		if ( strcmp( strType.c_str(), "string" ) == 0 ) {
			Json::Value& jsonValData = jsonValTmp["data"];
			strContentUTF8 = jsonValData["string"].asString();
			CHMUTF82T conv( strContentUTF8.c_str() );
			strContentUnicode = conv;
			tstrData += strContentUnicode;
		} else if ( strcmp( strType.c_str(), "tab" ) == 0 ) {
			tstrData += _T("	");
		} else if ( strcmp( strType.c_str(), "linefeed" ) == 0 ) {
			tstrData += _T("\r\n");
		}
	}

	return TRUE;
}

static unsigned int GetImageCountFromDataExport( const Json::Value& valRootDataExportJson ) {
	const Json::Value& aryDatas = valRootDataExportJson[ DATAEXPORTJSON_SECTION_DATAS ];
	unsigned int uDataCount = aryDatas.size();
	unsigned int uImageCount = 0;
	std::string strDataType;

	if ( uDataCount == 0 )
		return 0;
	uImageCount = 0;
	for ( unsigned int uIndex = 0; uIndex < uDataCount; ++uIndex ) {
		const Json::Value& valTmp = aryDatas[ uIndex ];
		strDataType = valTmp["type"].asString();
		if ( strcmp( strDataType.c_str(), "image" ) == 0 ) {
			++uImageCount;
		}
	}

	return uImageCount;
}

void HMEditorDoPaste( HMEditorRoot* pEditorRoot ) {
	ClipBoardPasteEngine engineClipBoard;
	ClipBoardDataImportBuilderBase* pDataImportBuilder = NULL;
	
	// add ClipBoardDataImportBuilderJson
	pDataImportBuilder = new ClipBoardDataImportBuilderJson();
	if ( !engineClipBoard.AddDataImportBuilder( pDataImportBuilder ) ) {
		delete pDataImportBuilder;
		pDataImportBuilder = NULL;
	}
	// add ClipBoardDataImportBuilderUnicodeText
	pDataImportBuilder = new ClipBoardDataImportBuilderUnicodeText();
	if ( !engineClipBoard.AddDataImportBuilder( pDataImportBuilder ) ) {
		delete pDataImportBuilder;
		pDataImportBuilder = NULL;
	}
	// add ClipBoardDataImportBuilderHBITMAP
	pDataImportBuilder = new ClipBoardDataImportBuilderHBITMAP();
	if ( !engineClipBoard.AddDataImportBuilder( pDataImportBuilder ) ) {
		delete pDataImportBuilder;
		pDataImportBuilder = NULL;
	}


	engineClipBoard.DoPaste( pEditorRoot );


}

void HMEditorDoCopy( HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return;
	}
	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	std::string strDataExportJson;
	Json::Reader jsonReader;
	Json::Value jsonRoot;
	unsigned int uImageDataCount;
	unsigned int uDataCount;
	std::basic_string< TCHAR > tstrData;

	//
	if ( pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_INIT )
		return;
	if ( !pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosObjForward, &pPosObjBackward ) )
		return;
	if ( !::ExportDataJson( pEditorRoot, pPosObjForward, pPosObjBackward, strDataExportJson ) )
		return;
	if ( !::OpenClipboard( NULL ) )
		return;
	CFuncPack fpkCloseClipboard( ::CloseClipboard );
	::EmptyClipboard();

	// save as CF_NAME_HMEDITOR_DATAEXPORT_JSON format.
	HMEditorDataExportJson2ClipBoard( strDataExportJson );

	// 

	// 
	if ( !jsonReader.parse( strDataExportJson, jsonRoot ) ) {
		assert( FALSE );
		return;
	}
	//
	uDataCount = jsonRoot[ DATAEXPORTJSON_SECTION_DATAS ].size();
	//
	if ( uDataCount == 0 )
		return;
	if ( GetPureTextFromDataExport( jsonRoot, tstrData ) ) {
		SetClipboardTextT( tstrData );
		return;
	}
	uImageDataCount = GetImageCountFromDataExport( jsonRoot );
	if ( uImageDataCount > 0 ) {
		// do something.
	}
}

void HMEditorDoCut( HMEditorRoot* pEditorRoot ) {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return;
	}

	//
	HMEditorDoCopy( pEditorRoot );

	//
	if ( pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_INIT )
		return; //no stuff object have been picked.
	pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( pEditorRoot );
}

BOOL HMEditorDataExportJson2ClipBoard( const std::string& strDataExportJson ) {
	HGLOBAL hglbCopy;
	LPSTR lpStrCopy = NULL;
	unsigned int uBufSize = 0;
	unsigned int uCFHMEditorDataExportJson;

	uCFHMEditorDataExportJson = ::RegisterClipboardFormat( CF_NAME_HMEDITOR_DATAEXPORT_JSON );
	//
	uBufSize = ( strDataExportJson.length() + 1 )*sizeof( char );
	hglbCopy = GlobalAlloc( GMEM_MOVEABLE, uBufSize );
	if ( !hglbCopy )
		return FALSE;
	lpStrCopy = (LPSTR)::GlobalLock( hglbCopy ); 
	memset( lpStrCopy, 0, uBufSize );
	strcpy( lpStrCopy, strDataExportJson.c_str() );
	lpStrCopy[ strDataExportJson.length() ] = '\0';
	::GlobalUnlock( hglbCopy );
	//
	::SetClipboardData( uCFHMEditorDataExportJson, hglbCopy );
	return TRUE;
}

BOOL CreatePosObj( HMEditorRoot* pEditorRoot, POINT ptInCavans, PosObjBase** ppPosObjNew ) {
	if ( !pEditorRoot || !ppPosObjNew ) {
		assert( FALSE );
		return FALSE;
	}
	return pEditorRoot->m_pEditorLayoutEngine->CreatePosObj( ptInCavans.x, ptInCavans.y, ppPosObjNew );
}

BOOL InsertRawTextT( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjInsert, const std::basic_string< TCHAR >& tstrRawText, unsigned int uFontId, COLORREF txtColor, BOOL bSetPickState ) {
	if ( !pEditorRoot || ( tstrRawText.length() == 0 ) || !pPosObjInsert
		|| !FONTDEPOSITORY_INSTANCE->HasFont( uFontId ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	CDataImportRawTextT dataImportRawTextT( tstrRawText, uFontId, txtColor, pEditorRoot, bSetPickState );

	if ( !dataImportRawTextT.CanImport2Editor() ) {
		assert( FALSE );
		return FALSE;
	}
	return dataImportRawTextT.DoImport2Editor( pPosObjInsert );
}

BOOL SetPickState( HMEditorRoot* pEditorRoot, unsigned int uStuffObjIdForward, unsigned int uStuffObjIdBackward ) {
	if ( !pEditorRoot ) {
		assert( FALSE );
		return FALSE;
	}
	unsigned int uStuffObjIndexForward;
	unsigned int uStuffObjIndexBackward;
	StuffObjBase* pStuffObjForward = NULL;
	StuffObjBase* pStuffObjBackward = NULL;
	unsigned int uSSLCount;
	unsigned int uSSLIndex;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	PosObjBase* pPosObjForward = NULL;
	PosObjBase* pPosObjBackward = NULL;

	if ( !pEditorRoot->m_pEditorData->GetStuffObjIndex( uStuffObjIdForward, uStuffObjIndexForward ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !pEditorRoot->m_pEditorData->GetStuffObjIndex( uStuffObjIdBackward, uStuffObjIndexBackward ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( uStuffObjIdBackward < uStuffObjIdForward ) {
		assert( FALSE );
		return FALSE;
	}
	//
	pStuffObjForward = pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndexForward );
	pStuffObjBackward = pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndexBackward );
	if ( !pStuffObjForward || !pStuffObjBackward ) {
		assert( FALSE );
		return FALSE;
	}
	// create pPosObjForward
	uSSLCount = pStuffObjForward->GetSSLInfoCount();
	if ( uSSLCount == 0 ) {
		assert( FALSE );
		return FALSE;
	}
	pSSLInfo = pStuffObjForward->GetSSLInfo( 0 );
	if ( !pSSLInfo ) {
		assert( FALSE );
		return FALSE;
	}
	pPosObjForward = pStuffObjForward->CreatePosObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart, pEditorRoot );
	if ( !pPosObjForward ) {
		pPosObjForward = new CPosObjStone( uStuffObjIndexForward, CPosObjStone::ESIDETYPE_LEFT );
	}
	CFuncPack fpkDelPosObjForward( gfnDelAnyObj< PosObjBase >, pPosObjForward );
	// create pPosObjBackward
	uSSLCount = pStuffObjBackward->GetSSLInfoCount();
	if ( uSSLCount == 0 ) {
		assert( FALSE );
		return FALSE;
	}
	pSSLInfo = pStuffObjBackward->GetSSLInfo( uSSLCount - 1 );
	if ( !pSSLInfo ) {
		assert( FALSE );
		return FALSE;
	}
	pPosObjBackward = pStuffObjBackward->CreatePosObj( pSSLInfo->m_uLineIndex, pSSLInfo->m_uPosStart + pSSLInfo->m_uSpace, pEditorRoot );
	if ( !pPosObjBackward ) {
		pPosObjBackward = new CPosObjStone( uStuffObjIndexBackward, CPosObjStone::ESIDETYPE_RIGHT );
	}
	CFuncPack fpkDelPosObjBackward( gfnDelAnyObj< PosObjBase >, pPosObjBackward );
	//
	pEditorRoot->m_pEditorPickEngine->SetPickRange( pPosObjForward, pPosObjBackward );
	return TRUE;
}	

BOOL CreateZoomScaledFontId( HMEditorRoot* pEditorRoot, unsigned int uFontIdOrigin, unsigned int& uFontIdZoomScale ) {
	if ( !FONTDEPOSITORY_INSTANCE->HasFont( uFontIdOrigin ) )
		return FALSE;
	const FontObject* pFontObj = NULL;
	LOGFONT lFont;

	// 
	pFontObj = FONTDEPOSITORY_INSTANCE->GetFontObj( uFontIdOrigin );
	CMemFuncPack mfpkReleaseFont( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontIdOrigin );
	pFontObj->GetLOGFONT( lFont );
	lFont.lfHeight = (int)lFont.lfHeight * (int)pEditorRoot->m_pEditorCfgParam->GetZoomScale() / (int)ZOOMSCALE_RAW;
	//
	uFontIdZoomScale = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	return TRUE;
}

BOOL CreateStuffObjString( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson ) {
	if ( !valData.isObject() || !ppStuffObjNew || !pDataImportJson ) {
		assert( FALSE );
		return FALSE;
	}
	Json::Value valTmp;
	std::string strDataType;
	unsigned int uFontIndex;
	unsigned int uTxtColorIndex;
	std::string utf8strData;
	std::basic_string< TCHAR > tstrData;
	LOGFONT lFont;
	unsigned int uFontId;
	COLORREF txtClr;

	valTmp = valData["type"];
	if ( !valTmp.isString() )
		return FALSE;
	strDataType = valTmp.asString();
	if ( strDataType != "string" ) {
		assert( FALSE );
		return FALSE;
	}
	const Json::Value& jsonStringData = valData["data"];
	if ( !jsonStringData.isObject() ) {
		assert( FALSE );
		return FALSE;
	}

	// get uFontId.
	valTmp = jsonStringData["font"];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	uFontIndex = valTmp.asInt();
	if ( !pDataImportJson->GetLogFont( uFontIndex, lFont ) ) {
		assert( FALSE );
		return FALSE;
	}
	uFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	CMemFuncPack mfpkReleaseFontRef( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontId );

	// get txtClr.
	valTmp = jsonStringData["txtcolor"];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	uTxtColorIndex = valTmp.asInt();
	if ( !pDataImportJson->GetColor( uTxtColorIndex, txtClr ) ) {
		assert( FALSE );
		return FALSE;
	}

	// get tstrData.
	valTmp = jsonStringData["string"];
	if ( !valTmp.isString() ) {
		assert( FALSE );
		return FALSE;
	}
	utf8strData = valTmp.asString();
	CHMUTF82T _conv( utf8strData.c_str() );
	tstrData = _conv;

	//
	*ppStuffObjNew = new CStuffObjTxtSeg( tstrData, uFontId, txtClr, pDataImportJson->GetHMEditorRoot()->m_pEditorView->GetCanvas() );

	return TRUE;
}

BOOL CreateStuffObjTab( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson ) {
	if ( !valData.isObject() || !ppStuffObjNew || !pDataImportJson ) {
		assert( FALSE );
		return FALSE;
	}
	Json::Value valTmp;
	std::string strDataType;
	unsigned int uFontIndex;
	LOGFONT lFont;
	unsigned int uFontId;


	valTmp = valData["type"];
	if ( !valTmp.isString() )
		return FALSE;
	strDataType = valTmp.asString();
	if ( strDataType != "tab" ) {
		assert( FALSE );
		return FALSE;
	}
	//
	const Json::Value& jsonTabData = valData["data"];
	if ( !jsonTabData.isObject() ) {
		assert( FALSE );
		return FALSE;
	}
	// get uFontId
	valTmp = jsonTabData[ "font" ];
	if ( !valTmp.isInt() ) {
		assert( FALSE );
		return FALSE;
	}
	uFontIndex = valTmp.asInt();
	if ( !pDataImportJson->GetLogFont( uFontIndex, lFont ) ) {
		assert( FALSE );
		return FALSE;
	}
	uFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	CMemFuncPack mfpkReleaseFontRef( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontId );

	//
	*ppStuffObjNew = new CStuffObjTab( uFontId, pDataImportJson->GetHMEditorRoot()->m_pEditorView->GetCanvas() );
	return TRUE;
}

BOOL CreateStuffObjImage( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson ) {
	if ( !valData.isObject() || !ppStuffObjNew || !pDataImportJson ) {
		assert( FALSE );
		return FALSE;
	}
	Json::Value valTmp;
	std::string strDataType;
	std::string utf8strImageFilePath;
	std::basic_string< TCHAR > tstrImageFilePath;

	valTmp = valData["type"];
	if ( !valTmp.isString() )
		return FALSE;
	strDataType = valTmp.asString();
	if ( strDataType != "image" ) {
		assert( FALSE );
		return FALSE;
	}
	// get tstrImageFilePath.
	const Json::Value& jsonImageData = valData["data"];
	valTmp = jsonImageData["filepath"];
	if ( !valTmp.isString() )
		return FALSE;
	utf8strImageFilePath = valTmp.asString();
	CHMUTF82T _conv( utf8strImageFilePath.c_str() );
	tstrImageFilePath = _conv;
	//
	if ( ::IsGifFile( tstrImageFilePath ) ) {
		*ppStuffObjNew = new CStuffObjPicGif( tstrImageFilePath );
	} else {
		*ppStuffObjNew = new CStuffObjPicGdiplus( tstrImageFilePath );
	}

	return TRUE;
}

BOOL CreateStuffObjLineFeed( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson ) {
	if ( !valData.isObject() || !ppStuffObjNew || !pDataImportJson ) {
		assert( FALSE );
		return FALSE;
	}
	Json::Value valTmp;
	std::string strDataType;

	valTmp = valData["type"];
	if ( !valTmp.isString() )
		return FALSE;
	strDataType = valTmp.asString();
	if ( strDataType != "linefeed" ) {
		assert( FALSE );
		return FALSE;
	}

	//
	*ppStuffObjNew = new CStuffObjLineFeed( pDataImportJson->GetHMEditorRoot()->m_pEditorView->GetCanvas(), pDataImportJson->GetHMEditorRoot()->m_pEditorLayoutEngine );
	return TRUE;
}

BOOL GetPickedStuffObjIds( HMEditorRoot* pEditorRoot, std::deque< unsigned int >& containerStuffObjIds ) {
	if ( !pEditorRoot )
		return FALSE;
	const PosObjBase* pPosObjForward = NULL;
	const PosObjBase* pPosObjBackward = NULL;
	unsigned int uStuffObjIndexBegin;
	unsigned int uStuffObjIndexEnd;
	StuffObjBase* pStuffObj = NULL;

	containerStuffObjIds.clear();
	if ( !pEditorRoot->m_pEditorPickEngine->GetPickRange( &pPosObjForward, &pPosObjBackward ) )
		return FALSE;
	if ( !pPosObjForward || !pPosObjBackward )
		return FALSE;
	if ( !pPosObjForward->IsLessEqual( pPosObjBackward, pEditorRoot ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	if ( !pPosObjForward->HitTest( uStuffObjIndexBegin, pEditorRoot ) )
		return FALSE;
	if ( !pPosObjBackward->HitTest( uStuffObjIndexEnd, pEditorRoot ) )
		return FALSE;
	if ( uStuffObjIndexEnd < uStuffObjIndexBegin ) {
		assert( FALSE );
		return FALSE;
	}

	for ( unsigned int uStuffObjIndex = uStuffObjIndexBegin; uStuffObjIndex <= uStuffObjIndexEnd; ++uStuffObjIndex ) {
		pStuffObj = pEditorRoot->m_pEditorData->GetStuffObj( uStuffObjIndex );
		if ( !pStuffObj ) {
			assert( FALSE );
			containerStuffObjIds.clear();
			return FALSE;
		}
		containerStuffObjIds.push_back( pStuffObj->GetId() );
	}
	return TRUE;
}
