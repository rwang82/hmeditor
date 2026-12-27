#include "stdafx.h"
#include "DataImportJson.h"
#include "DataExportJson.h"
#include "PositionObj.h"
#include "StuffObjBase.h"
#include "HMEditorData.h"
#include "HMEditorMisc.h"
#include "HMEditorRoot.h"
#include "HMEditorCfgParam.h"
#include "funcpack.h"
#include <assert.h>
//
#define DIJ_FLAG_NONE (0x00000000)
#define DIJ_FLAG_INIT_SUCCESS (0x00000001)
#define DIJ_FLAG_SETPICKSTATE (0x00000002)
//
CDataImportJson::CDataImportJson( const std::basic_string< char >& strDataJson, HMEditorRoot* pHMEditorRoot, BOOL bSetPickState )
: HMEditorDataImportBase( pHMEditorRoot )
, m_uFlag( bSetPickState ? DIJ_FLAG_SETPICKSTATE : DIJ_FLAG_NONE ) {
	_Init( strDataJson );
}

CDataImportJson::~CDataImportJson() {

}

BOOL CDataImportJson::CanImport2Editor() {
	
	return (m_uFlag & DIJ_FLAG_INIT_SUCCESS);
}

BOOL CDataImportJson::DoImport2Editor( const PosObjBase* pPosObjInsert ) {
	const Json::Value& aryDatas = m_valRoot[DATAEXPORTJSON_SECTION_DATAS];
	std::string strDataType;
	fnCreateStuffObjType pfnStuffObjCreator = NULL;
	StuffObjBase* pStuffObjNew = NULL;
	std::deque< StuffObjBase* > containerStuffObjNeedImport;
	StuffObjBase** aryStuffObjPointer = NULL;
	BOOL bInsertSuccess = FALSE;
	unsigned int uStuffObjId1st;
	unsigned int uStuffObjIdLast;
	unsigned int uStuffObjNewCount;

#ifdef _DEBUG
	DWORD dwTickBegin;
	DWORD dwTickEnd;
	TCHAR szMsg[200];

	dwTickBegin = ::GetTickCount();
#endif //_DEBUG

	for ( unsigned int uDataIndex = 0; uDataIndex<aryDatas.size(); ++uDataIndex ) {
		const Json::Value& valData = aryDatas[ uDataIndex ];
		if ( !valData.isObject() )
			continue;
		const Json::Value& valDataType = valData[ "type" ];
		if ( !valDataType.isString() )
			continue;
		strDataType = valDataType.asString();
		//
		pfnStuffObjCreator = _GetStuffObjCreator( strDataType );
		if ( !pfnStuffObjCreator )
			continue;
		pStuffObjNew = NULL;
		if ( !(*pfnStuffObjCreator)( valData, &pStuffObjNew, this ) )
			continue;
		if ( !pStuffObjNew ) {
			assert( FALSE );
			continue;
		}
		// a picture node whose file is gone (pasted on another machine, cache
		// cleaned): skip that node, keep the content around it. Inserting it
		// would be refused as a whole batch and the paste would be lost.
		if ( !HMEditorData::IsStuffObjInsertable( pStuffObjNew ) ) {
			delete pStuffObjNew;
			continue;
		}
		containerStuffObjNeedImport.push_back( pStuffObjNew );
	}
	if ( containerStuffObjNeedImport.size() == 0 )
		return FALSE;

#ifdef _DEBUG
	dwTickEnd = ::GetTickCount();
	_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("create all stuffobj time:%dms\n"), dwTickEnd - dwTickBegin );
	::OutputDebugString( szMsg );
	
#endif //_DEBUG

	//
	aryStuffObjPointer = new StuffObjBase*[ containerStuffObjNeedImport.size() ];
	CFuncPack fpkDelStuffObjPointerArray( gfnDelArray< StuffObjBase* >, aryStuffObjPointer );
	for ( unsigned int uIndexNeedImport = 0; uIndexNeedImport<containerStuffObjNeedImport.size(); ++uIndexNeedImport ) {
		aryStuffObjPointer[ uIndexNeedImport ] = containerStuffObjNeedImport[ uIndexNeedImport ];
	}
	
	uStuffObjNewCount = containerStuffObjNeedImport.size();
	uStuffObjId1st = containerStuffObjNeedImport[ 0 ]->GetId();
	uStuffObjIdLast = containerStuffObjNeedImport[ uStuffObjNewCount - 1 ]->GetId();
	//
	bInsertSuccess = pPosObjInsert->InsertStuffObjs( m_pEditorRoot, aryStuffObjPointer, containerStuffObjNeedImport.size() );
	if ( bInsertSuccess && ( m_uFlag & DIJ_FLAG_SETPICKSTATE ) ) {
		SetPickState( m_pEditorRoot, uStuffObjId1st, uStuffObjIdLast );
	}

	return bInsertSuccess;
}

void CDataImportJson::_Init( const std::basic_string< char >& strDataJson ) {
	Json::Reader jsonReader;

	if( !jsonReader.parse( strDataJson, m_valRoot ) )
		return;
	if ( !_GetAllLogFont( m_valRoot, m_containerLogFont ) )
		return;
	if ( !_GetAllColor( m_valRoot, m_containerColor ) )
		return;

	m_pEditorRoot->m_pEditorCfgParam->FillAllStuffObjCreator( this );
	
	m_uFlag |= DIJ_FLAG_INIT_SUCCESS;
}

fnCreateStuffObjType CDataImportJson::_GetStuffObjCreator( const std::string& strDataType ) {
	if ( !_HasStuffObjCreator( strDataType ) )
		return NULL;
	stuffobjcreator_map_type::iterator itStuffObjCreator;

	itStuffObjCreator = m_mapType2Creator.find( strDataType );
	return itStuffObjCreator->second;
}

BOOL CDataImportJson::_HasStuffObjCreator( const std::string& strDataType ) {
	return m_mapType2Creator.find( strDataType ) != m_mapType2Creator.end();
}

BOOL CDataImportJson::GetLogFont( unsigned int ulFontIndex, LOGFONT& lFont ) {
	if ( ulFontIndex >= m_containerLogFont.size() )
		return FALSE;
	lFont = m_containerLogFont[ ulFontIndex ];
	return TRUE;
}

BOOL CDataImportJson::GetColor( unsigned int uColorIndex, COLORREF& clr ) {
	if ( uColorIndex >= m_containerColor.size() )
		return FALSE;
	clr = m_containerColor[ uColorIndex ];
	return TRUE;
}

BOOL CDataImportJson::RegStuffObjCreator( const std::string& strDataType, fnCreateStuffObjType pfnStuffObjCreator ) {
	if ( !pfnStuffObjCreator ) {
		assert( FALSE );
		return FALSE;
	}
	if ( _HasStuffObjCreator( strDataType ) )
		return FALSE;
	m_mapType2Creator[ strDataType ] = pfnStuffObjCreator;
	return TRUE;
}

BOOL CDataImportJson::_GetAllLogFont( const Json::Value& jsonRoot, std::deque< LOGFONT >& containerlFont ) {
	return ::GetAllLogFont( m_valRoot, containerlFont );
}

BOOL CDataImportJson::_GetAllColor( const Json::Value& jsonRoot, std::deque< COLORREF >& containerColor ) {
	return ::GetAllColor( m_valRoot, containerColor );
}