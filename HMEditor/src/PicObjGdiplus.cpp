#include "stdafx.h"
#include "PicObjGdiplus.h"
#include "Gdiplus.h"
#include "HMEditorDefs.h"
#include <assert.h>
#include <tchar.h>

PicGdipObject::PicGdipObject( const string_type& strFilePath )
: PicObjBase( strFilePath ) 
, m_pImage( NULL )
{
	memset( &m_size, 0, sizeof( SIZE ) );

	_Init();
}

PicGdipObject::~PicGdipObject() {
	_Uninit();
}

BOOL PicGdipObject::IsValid() {
	return (m_pImage != NULL);
}

unsigned int PicGdipObject::GetType() {
	return PICOBJTYPE_GDIPLUS;
}

Gdiplus::Image* PicGdipObject::GetImage() {
	return m_pImage;
}

void PicGdipObject::_Init() {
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
		_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("HMEditor: load image failed, path:%s\n"), m_strFilePath.c_str() );
		::OutputDebugString( szMsg );
		delete m_pImage;
		m_pImage = NULL;
		return;
	}

	// get m_size
	m_size.cx = m_pImage->GetWidth();
	m_size.cy = m_pImage->GetHeight();
}

void PicGdipObject::_Uninit() {
	if ( m_pImage ) {
		delete m_pImage;
		m_pImage = NULL;
	}
}
