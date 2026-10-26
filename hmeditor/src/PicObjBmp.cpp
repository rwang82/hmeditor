#include "stdafx.h"
#include "PicObjBmp.h"
#include "HMEditorDefs.h"

PicBmpObject::~PicBmpObject() {
	if ( m_hBitmap ) {
		::DeleteObject( m_hBitmap );
		m_hBitmap = NULL;
	}
}

PicBmpObject::PicBmpObject( const string_type& strFilePath )
: PicObjBase( strFilePath )
, m_hBitmap( NULL ) {
	if ( 0 != _taccess( m_strFilePath.c_str(), 0 ) )
		return;
	m_hBitmap = (HBITMAP)::LoadImage( NULL, m_strFilePath.c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE );
	if ( !m_hBitmap )
		return;
	BITMAP bm;

	memset( &m_size, 0, sizeof(SIZE) );
	::GetObject( m_hBitmap, sizeof( bm ), &bm ); 
	m_size.cx = bm.bmWidth;
	m_size.cy = bm.bmHeight;
}

BOOL PicBmpObject::IsValid() {
	return ( m_hBitmap!=NULL );
}

unsigned int PicBmpObject::GetType() {
	return PICOBJTYPE_BMP;
}