#include "stdafx.h"
#include "HMEditorCfgParam.h"
#include "HMEditorEventDefs.h"
#include "HMEditorDefs.h"
#include "HMEditorMisc.h"
#include "DataImportJson.h"
#include <assert.h>
//
HMEditorCfgParam::HMEditorCfgParam()
: m_uZoomScale( ZOOMSCALE_RAW )
, m_bEnterNeedCtrl( FALSE )
, m_bReadOnly( FALSE )
, m_uTabStop( 4 )
, m_tstrCacheTmpDirPath( _T("") ) {
	m_clrTextSel = RGB( 255, 255, 255 );
	m_clrTextSelBk = RGB( 51, 153, 255 );
	m_clrLineFeedSelBk = m_clrTextSelBk;
	_Init();
}

HMEditorCfgParam::~HMEditorCfgParam() {

}

void HMEditorCfgParam::_Init() {
	RegStuffObjCreator( "string", CreateStuffObjString );
	RegStuffObjCreator( "tab", CreateStuffObjTab );
	RegStuffObjCreator( "image", CreateStuffObjImage );
	RegStuffObjCreator( "linefeed", CreateStuffObjLineFeed );
}

void HMEditorCfgParam::_CreateCacheTmpDirPath( string_type& tstrCacheTmpDirPath ) {
	TCHAR szFilePath[ MAX_PATH ];
	TCHAR* pPosBackSlash = NULL;

	if ( !::GetModuleFileName( NULL, szFilePath, MAX_PATH ) ) {
		tstrCacheTmpDirPath = _T("C:\\");
		return;
	}
	pPosBackSlash = _tcsrchr( szFilePath, _T('\\') );
	_tcsncpy_s( pPosBackSlash+1, _countof( szFilePath ) - ( pPosBackSlash + 1 - szFilePath ), _T("HMEditorImageCache"), _TRUNCATE );
	//
	if ( _taccess_s( szFilePath, 0 ) == 0 ) {
		tstrCacheTmpDirPath = szFilePath;
		return;
	} else {
		if ( !::CreateDirectory( szFilePath, NULL ) ) {
			tstrCacheTmpDirPath = _T("C:\\");
			return;
		} else {
			tstrCacheTmpDirPath = szFilePath;
			return;
		}
	}

	assert( FALSE );
	return;
}

void HMEditorCfgParam::GetCacheTmpDirPath( string_type& tstrCacheTmpDirPath ) {
	if ( m_tstrCacheTmpDirPath.length() != 0 ) {
		tstrCacheTmpDirPath = m_tstrCacheTmpDirPath;
		return;
	}
	//
	_CreateCacheTmpDirPath( m_tstrCacheTmpDirPath );
	tstrCacheTmpDirPath = m_tstrCacheTmpDirPath;
}

void HMEditorCfgParam::SetCacheTmpDirPath( const string_type& tstrCacheTmpDirPath ) {
	if ( _taccess( tstrCacheTmpDirPath.c_str(), 0 ) != 0 ) {
		assert( FALSE );
		return;
	}
	if ( !IsDirectory( tstrCacheTmpDirPath ) ) 
		return;

	m_tstrCacheTmpDirPath = tstrCacheTmpDirPath;
}

BOOL HMEditorCfgParam::ZoomIn() {
	unsigned int uZoomScaleOld;

	uZoomScaleOld = m_uZoomScale;
	if ( m_uZoomScale < ZOOMSCALE_MAX )
		++m_uZoomScale;
	if ( uZoomScaleOld == m_uZoomScale )
		return FALSE;
	//
	Notify( HMEDITORDATA_EVENT_ZOOMSCALE_CHANGE, m_uZoomScale, uZoomScaleOld );
	return TRUE;
}

BOOL HMEditorCfgParam::ZoomOut() {
	unsigned int uZoomScaleOld;

	uZoomScaleOld = m_uZoomScale;
	if ( m_uZoomScale > ZOOMSCALE_MIN )
		--m_uZoomScale;
	if ( uZoomScaleOld == m_uZoomScale )
		return FALSE;
	//
	Notify( HMEDITORDATA_EVENT_ZOOMSCALE_CHANGE, m_uZoomScale, uZoomScaleOld );
	return TRUE;
}

void HMEditorCfgParam::SetReadOnly( BOOL bReadOnly ) {
	if ( m_bReadOnly == bReadOnly )
		return;
	//
	m_bReadOnly = bReadOnly;
	Notify( HMEDITORCFGPARAM_EVENT_READONLY_CHANGE, (LPARAM)bReadOnly, (LPARAM)!bReadOnly );
}


BOOL HMEditorCfgParam::RegStuffObjCreator( const std::string& strDataType, fnCreateStuffObjType pfnStuffObjCreator ) {
	if ( !pfnStuffObjCreator ) {
		assert( FALSE );
		return FALSE;
	}
	if ( _HasStuffObjCreator( strDataType ) )
		return FALSE;
	m_mapType2Creator[ strDataType ] = pfnStuffObjCreator;
	return TRUE;
}

BOOL HMEditorCfgParam::_HasStuffObjCreator( const std::string& strDataType ) {
	return m_mapType2Creator.find( strDataType ) != m_mapType2Creator.end();
}

fnCreateStuffObjType HMEditorCfgParam::_GetStuffObjCreator( const std::string& strDataType ) {
	if ( !_HasStuffObjCreator( strDataType ) )
		return NULL;
	stuffobjcreator_map_type::iterator itStuffObjCreator;

	itStuffObjCreator = m_mapType2Creator.find( strDataType );
	return itStuffObjCreator->second;
}

void HMEditorCfgParam::FillAllStuffObjCreator( CDataImportJson* pDataImportJson ) {
	if ( !pDataImportJson )
		return;
	stuffobjcreator_map_type::iterator itStuffObjCreator, iendStuffObjCreator;

	iendStuffObjCreator = m_mapType2Creator.end();
	for ( itStuffObjCreator = m_mapType2Creator.begin(); itStuffObjCreator != iendStuffObjCreator; ++itStuffObjCreator ) {
		pDataImportJson->RegStuffObjCreator( itStuffObjCreator->first, itStuffObjCreator->second );
	}
}

