#include "stdafx.h"
#include "ClipBoardDataImportBuilderUnicodeText.h"
#include "DataImportJson.h"
#include "HMEditorCharConv.h"
#include "HMEditorMisc.h"
#include "FontDepository.h"
#include "DataImportRawTextT.h"
#include "funcpack.h"
#include "memfuncpack.h"
#include <assert.h>
#include <string>

ClipBoardDataImportBuilderUnicodeText::ClipBoardDataImportBuilderUnicodeText() {

}

ClipBoardDataImportBuilderUnicodeText::~ClipBoardDataImportBuilderUnicodeText() {

}

unsigned int ClipBoardDataImportBuilderUnicodeText::GetClipboardFormat() {
	return CF_UNICODETEXT;
}

BOOL ClipBoardDataImportBuilderUnicodeText::CreateDataImportObj( HMEditorRoot* pEditorRoot, HMEditorDataImportBase** ppHMEditorDataImport ) {
	if ( !pEditorRoot || !ppHMEditorDataImport ) {
		assert( FALSE );
		return FALSE;
	}
	HANDLE hglData;
	std::basic_string< WCHAR > wstrData;
	std::basic_string< TCHAR > tstrData;
	CDataImportJson* pDataImportJson = NULL;
	unsigned int uCurFontId;
	LOGFONT lFontCur;
	COLORREF curTxtClr;

	hglData = ::GetClipboardData( CF_UNICODETEXT );
	if ( !hglData ) {
		return FALSE;
	}
	//
	wstrData = (LPWSTR)GlobalLock( hglData ); 
	CFuncPack fpkGlobalUnlock( ::GlobalUnlock, hglData );
	//
	CHMW2T _conv( wstrData.c_str() );
	tstrData = (const TCHAR*)_conv;
	
	// get uCurFontId.
	if ( !GetCurCaretHitTestFont( pEditorRoot, uCurFontId ) ) {
		memset( &lFontCur, 0, sizeof(LOGFONT) );
		lFontCur.lfCharSet = ANSI_CHARSET;
		_tcscpy_s( lFontCur.lfFaceName, _T("Î¢ÈíÑÅºÚ") );
		lFontCur.lfHeight = 22;
		uCurFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFontCur );
	}
	CMemFuncPack mfpkReleaseFontRef( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uCurFontId );
	// get curTxtClr.
	if ( !GetCurCaretHitTestTextColor( pEditorRoot, curTxtClr ) ) {
		curTxtClr = RGB( 200, 200, 200 );
	}

	//
	*ppHMEditorDataImport = new CDataImportRawTextT( tstrData, uCurFontId, curTxtClr, pEditorRoot );
	return TRUE;
}