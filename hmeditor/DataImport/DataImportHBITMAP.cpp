#include "stdafx.h"
#include "DataImportHBITMAP.h"
#include "HMEditorRoot.h"
#include "HMEditorCfgParam.h"
#include "StuffObjPicGdiplus.h"
#include "PositionObj.h"
#include "Gdiplus.h"
#include <assert.h>

CDataImportHBITMAP::CDataImportHBITMAP( HBITMAP hBitmap, HMEditorRoot* pEditorRoot )
: HMEditorDataImportBase( pEditorRoot )
, m_tstrPicFilePath( _T("") ) {
	string_type tstrCachePicFilePath;

	if ( _CreateCachePicFilePath( tstrCachePicFilePath ) ) {
		if ( hBitmap ) {
			if ( _SaveHBITMAP2File( hBitmap, tstrCachePicFilePath ) )
				m_tstrPicFilePath = tstrCachePicFilePath;
		}
	}
}

CDataImportHBITMAP::~CDataImportHBITMAP() {

}

BOOL CDataImportHBITMAP::CanImport2Editor() {
	return m_tstrPicFilePath.length() > 0;
}

BOOL CDataImportHBITMAP::DoImport2Editor( const PosObjBase* pPosObjInsert ) {
	if ( !pPosObjInsert || ( m_tstrPicFilePath.length() == 0 ) ) {
		assert( FALSE );
		return FALSE;
	}

	return pPosObjInsert->InsertStuffObj( m_pEditorRoot, new CStuffObjPicGdiplus( m_tstrPicFilePath ) );
}

BOOL CDataImportHBITMAP::_SaveHBITMAP2File( HBITMAP hBitmap, const string_type& tstrPicFilePath ) {
	Gdiplus::Bitmap* pBitmap = NULL;
	Gdiplus::Status res;
	CLSID pngClsid;
	
	pBitmap = Gdiplus::Bitmap::FromHBITMAP( hBitmap, NULL );
	if ( !pBitmap )
		return FALSE;
	_GetEncoderClsid( L"image/bmp", &pngClsid);
	res = pBitmap->Save( tstrPicFilePath.c_str(), &pngClsid, NULL );
	return res == Gdiplus::Ok;
}

int CDataImportHBITMAP::_GetEncoderClsid(const WCHAR* format, CLSID* pClsid)
{
	UINT  num = 0;          // number of image encoders
	UINT  size = 0;         // size of the image encoder array in bytes

	Gdiplus::ImageCodecInfo* pImageCodecInfo = NULL;

	Gdiplus::GetImageEncodersSize(&num, &size);
	if(size == 0)
		return -1;  // Failure

	pImageCodecInfo = (Gdiplus::ImageCodecInfo*)(malloc(size));
	if(pImageCodecInfo == NULL)
		return -1;  // Failure

	GetImageEncoders(num, size, pImageCodecInfo);

	for(UINT j = 0; j < num; ++j)
	{
		if( wcscmp(pImageCodecInfo[j].MimeType, format) == 0 )
		{
			*pClsid = pImageCodecInfo[j].Clsid;
			free(pImageCodecInfo);
			return j;  // Success
		}    
	}

	free(pImageCodecInfo);
	return -1;  // Failure
}

BOOL CDataImportHBITMAP::_CreateCachePicFilePath( string_type& tstrCachePicFilePath ) {
	string_type tstrImageCacheDirPath;
	TCHAR szGuid[ 64 ] = {0};
	GUID guid;

	m_pEditorRoot->m_pEditorCfgParam->GetCacheTmpDirPath( tstrImageCacheDirPath );
	if (S_OK != ::CoCreateGuid(&guid))
		return FALSE;
	_sntprintf_s( szGuid, _countof( szGuid ), _TRUNCATE, _T("%08X-%04X-%04x-%02X%02X-%02X%02X%02X%02X%02X%02X")
		, guid.Data1
		, guid.Data2
		, guid.Data3
		, guid.Data4[0], guid.Data4[1]
		, guid.Data4[2], guid.Data4[3], guid.Data4[4], guid.Data4[5]
		, guid.Data4[6], guid.Data4[7] );
	//
	tstrCachePicFilePath = tstrImageCacheDirPath;
	tstrCachePicFilePath += _T("\\");
	tstrCachePicFilePath += szGuid;
	tstrCachePicFilePath += _T(".bmp");
	return TRUE;
}