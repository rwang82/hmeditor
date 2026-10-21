#include "stdafx.h"
#include "PicObjGif.h"
#include "HMEditorDefs.h"
#include <assert.h>
#include <tchar.h>

PicGifObject::~PicGifObject() {
	_Uninit();
}

PicGifObject::PicGifObject( const string_type& strFilePath ) 
: PicObjBase( strFilePath ) 
, m_pImage( NULL )
, m_uFrameIndexCur( 0 )
, m_uFrameCount( 0 )
, m_pPropertyItemFrameDelay( NULL ) {
	//
	memset( &m_size, 0, sizeof(SIZE) );
	//
	_Init();
}

Gdiplus::Image* PicGifObject::GetImage() {
	return m_pImage;
}

unsigned int PicGifObject::GetType() {
	return PICOBJTYPE_GIF;
}

BOOL PicGifObject::IsValid() {
	return m_pImage && ( m_uFrameCount >= 1 );
}

BOOL PicGifObject::SetCurFrameIndex( unsigned int uFrameIndex ) {
	if ( !m_pImage ) return FALSE;
	if ( m_uFrameCount == 0 ) {
		::OutputDebugString( _T("HMEditor: gif frame count is 0, broken gif file?\n") );
		return FALSE;
	}
	unsigned int uFrameIndexCur;
	
	uFrameIndexCur = uFrameIndex%m_uFrameCount;
	if ( uFrameIndexCur != m_uFrameIndexCur ) {
		GUID pageGuid = Gdiplus::FrameDimensionTime;

		//
		m_uFrameIndexCur = uFrameIndexCur;
		//
		m_pImage->SelectActiveFrame( &pageGuid, m_uFrameIndexCur );
	}

	return TRUE;
}

void PicGifObject::_Init() {
	unsigned int uDimensionsCount = 0;
	GUID* pDimensionIDs = NULL;
	unsigned int uSizePropertyFrameDelay;

	// create m_pImage.
	if ( m_pImage ) {
		assert( FALSE );
		delete m_pImage;
		m_pImage = NULL;
	}
	USES_CONVERSION;
	m_pImage = new Gdiplus::Image( CT2W( m_strFilePath.c_str() ), FALSE );
	if ( !m_pImage || ( m_pImage->GetLastStatus() != Gdiplus::Ok ) ) {
		TCHAR szMsg[ 512 ];
		_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("HMEditor: load gif image failed, path:%s\n"), m_strFilePath.c_str() );
		::OutputDebugString( szMsg );
		delete m_pImage;
		m_pImage = NULL;
		return;
	}
		
	// get m_size
	m_size.cx = m_pImage->GetWidth();
	m_size.cy = m_pImage->GetHeight();
	
	// get m_uFrameCount.
	uDimensionsCount = m_pImage->GetFrameDimensionsCount();
	pDimensionIDs = new GUID[ uDimensionsCount ];
	// Get the list of frame dimensions from the Image object.
	m_pImage->GetFrameDimensionsList(pDimensionIDs, uDimensionsCount);
	// Get the number of frames in the first dimension.
	m_uFrameCount = m_pImage->GetFrameCount(&pDimensionIDs[0]);
	delete pDimensionIDs;
	pDimensionIDs = NULL;

	// get m_pPropertyItemFrameDelay
	uSizePropertyFrameDelay = m_pImage->GetPropertyItemSize( PropertyTagFrameDelay );
	m_pPropertyItemFrameDelay = (Gdiplus::PropertyItem*)::malloc( uSizePropertyFrameDelay );
	m_pImage->GetPropertyItem( PropertyTagFrameDelay, uSizePropertyFrameDelay, m_pPropertyItemFrameDelay );
	
}

void PicGifObject::_Uninit() {
	if ( m_pPropertyItemFrameDelay ) {
		::free( m_pPropertyItemFrameDelay );
	}
	m_pPropertyItemFrameDelay = NULL;
	
	if ( m_pImage ) {
		delete m_pImage;
		m_pImage = NULL;
	}

}

BOOL PicGifObject::_GetFrameDelay( unsigned int uFrameIndex, unsigned int& uDelay ) {
	if ( uFrameIndex >= m_uFrameCount ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !m_pPropertyItemFrameDelay )
		return FALSE;
	uDelay = reinterpret_cast< long* >(m_pPropertyItemFrameDelay->value)[ uFrameIndex ] * 10;
	return TRUE;
}


