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
		// same recipe as the canvas default font (HMEditorCanvas): ASCII
		// face name GDI can realize on any code page, explicit ClearType quality
		memset( &lFontCur, 0, sizeof(LOGFONT) );
		lFontCur.lfCharSet = DEFAULT_CHARSET;
		lFontCur.lfHeight = 22;
		lFontCur.lfQuality = CLEARTYPE_QUALITY;
		_tcscpy_s( lFontCur.lfFaceName, _T("Microsoft YaHei") );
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