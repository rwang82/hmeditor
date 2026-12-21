#include "stdafx.h"
#include "HMEditorCanvas.h"
#include "HMEditorView.h"
#include "HMEditorData.h"
#include "HMEditorEventDefs.h"
#include "HMEditorDefs.h"
#include "FontDepository.h"
#include "tchar.h"
#include "FuncPack.h"
#include "MemFuncPack.h"
#include "Gdiplus.h"
#include <assert.h>
//
#define HMECFLAG_NONE (0x00000000)
#define HMECFLAG_STOP_UPDATECANVAS2VIEW (0x00000001)
//
static BOOL IsAvaliableRect( const RECT& rect );
//
HMEditorCanvas::HMEditorCanvas( HMEditorView* pEditorView )
: m_pEditorView( pEditorView )
, m_hCanvasDC( NULL )
, m_hCanvasBitmap( NULL )
, m_hCanvasBitmapOld( NULL )
, m_clrBK( COLOR_CANVAS_BK_DEFAULT )
, m_clrTxt( COLOR_CANVAS_TXT_DEFAULT )
, m_uCurFontId( 0 )
, m_hFontOrigin( NULL )
, m_uFlag( HMECFLAG_NONE )
, m_uStopUpdate2ViewRefCount( 0 ) {
	HDC hRealDC;
	unsigned int uFontId;

	// m_hCanvasDC
	hRealDC = ::GetDC( NULL );
	m_hCanvasDC = ::CreateCompatibleDC( hRealDC );
	::ReleaseDC( NULL, hRealDC );

	// m_rectViewInCanvas
	memset( &m_ptViewLTOriginInCanvas, 0, sizeof(POINT) );
	//m_ptViewLTOriginInCanvas.y = 12;
	
	// m_sizeCanvas & m_hCanvasBitmap
	//memset( &m_sizeCanvas )
	//m_sizeMemBitmap;
	m_sizeCanvas.cx = 200;
	m_sizeCanvas.cy = 200;
	_UpdateMemBitmap( m_sizeCanvas );
		
	// create m_uCurFontId
	// the font every typed character inherits (WM_CHAR takes the canvas
	// font). the face name must be ASCII and real: the former GBK literal
	// decayed into U+FFFD garbage, GDI did not know the face and - with
	// ANSI_CHARSET - realized the raster "MS Sans Serif", which cannot be
	// antialiased at any lfQuality. CLEARTYPE_QUALITY is asked for
	// explicitly so the result does not depend on the system's font
	// smoothing switch (DEFAULT_QUALITY renders aliased when it is off).
	LOGFONT lFont;
	memset( &lFont, 0, sizeof(LOGFONT) );
	lFont.lfCharSet = DEFAULT_CHARSET;
	lFont.lfHeight = -18;
	lFont.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lFont.lfFaceName, _T("Microsoft YaHei") );

	
	uFontId = FONTDEPOSITORY_INSTANCE->CreateFontObj( lFont );
	CMemFuncPack mfpkReleaseFontRef( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontId );
	_InitFont( uFontId );
}

HMEditorCanvas::~HMEditorCanvas() {
	_UnInitFont();

	if ( m_hCanvasBitmap ) {
		HBITMAP hBitmapTmp;
		hBitmapTmp = (HBITMAP)::SelectObject( m_hCanvasDC, m_hCanvasBitmapOld );
		m_hCanvasBitmapOld = NULL;
		assert( hBitmapTmp == m_hCanvasBitmap );
		::DeleteObject( m_hCanvasBitmap );
		m_hCanvasBitmap = NULL;
	}
	if ( m_hCanvasDC ) {
		::DeleteDC( m_hCanvasDC );
		m_hCanvasDC = NULL;
	}
	_ClearAllDirtyArea();
}

void HMEditorCanvas::AddStopUpdate2ViewRefCount() {
	++m_uStopUpdate2ViewRefCount;
	if ( !( m_uFlag & HMECFLAG_STOP_UPDATECANVAS2VIEW ) ) {
		m_uFlag |= HMECFLAG_STOP_UPDATECANVAS2VIEW;
	}
}

void HMEditorCanvas::ReleaseStopUpdate2ViewRefCount() {
	if ( m_uStopUpdate2ViewRefCount == 0 ) {
		assert( FALSE );
	} else {
		--m_uStopUpdate2ViewRefCount;
	}

	if ( m_uStopUpdate2ViewRefCount == 0 ) {
		if ( m_uFlag & HMECFLAG_STOP_UPDATECANVAS2VIEW ) {
			m_uFlag &= ~HMECFLAG_STOP_UPDATECANVAS2VIEW;
		}
	}
}

COLORREF HMEditorCanvas::SetTextColor( COLORREF clrText ) {
	assert( m_hCanvasDC );
	m_clrTxt = clrText;
	return ::SetTextColor( m_hCanvasDC, m_clrTxt );
}

COLORREF HMEditorCanvas::SetBkColor( COLORREF clrBk ) {
	assert( m_hCanvasDC );
	COLORREF clrBkOld;
	
	clrBkOld = ::SetBkColor( m_hCanvasDC, clrBk );
	assert( clrBkOld == m_clrBK );
	m_clrBK = clrBk;

	return clrBkOld;
}

BOOL HMEditorCanvas::SetFont( unsigned int uFontId ) {
	return _SetFont( uFontId );
}

BOOL HMEditorCanvas::_SetFont( unsigned int uFontId ) {
	assert( m_hFontOrigin );
	if ( uFontId == m_uCurFontId )
		return TRUE;
	if ( !FONTDEPOSITORY_INSTANCE->HasFont( uFontId )
		|| !FONTDEPOSITORY_INSTANCE->HasFont( m_uCurFontId ) )
		return FALSE;
	HFONT hCurFont;
	HFONT hFontOld;
	
	//
	FONTDEPOSITORY_INSTANCE->AddFontRef( uFontId );
	//
	hCurFont = FONTDEPOSITORY_INSTANCE->GetFontObj( uFontId )->GetHFONT();
	CMemFuncPack mfpkReleaseFont( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, uFontId );
	hFontOld = (HFONT)::SelectObject( m_hCanvasDC, hCurFont );
	// release the previous font only after deselecting it: at refcount 0 its
	// HFONT would be deleted while still selected in the DC - GDI refuses to
	// delete a selected object, leaking the handle.
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( m_uCurFontId );
	//
	m_uCurFontId = uFontId;
	return TRUE;
}

void HMEditorCanvas::_UnInitFont() {
	if ( !m_hFontOrigin || !m_hCanvasDC ) {
		assert( FALSE );
		return;
	}
	const FontObject* pFontObjCur = NULL;
	HFONT hFontTmp;

	hFontTmp = (HFONT)::SelectObject( m_hCanvasDC, m_hFontOrigin );
	//
#ifdef _DEBUG
	pFontObjCur = FONTDEPOSITORY_INSTANCE->GetFontObj( m_uCurFontId );
	CMemFuncPack mfpkReleaseCurFont( FONTDEPOSITORY_INSTANCE, &FontDepository::ReleaseFontRef, m_uCurFontId );
	assert( hFontTmp == pFontObjCur->GetHFONT() );
#endif //_DEBUG
	//
	FONTDEPOSITORY_INSTANCE->ReleaseFontRef( m_uCurFontId );
	m_hFontOrigin = NULL;
	m_uCurFontId = 0;
}

void HMEditorCanvas::_InitFont( unsigned int uFontId ) {
	if ( !FONTDEPOSITORY_INSTANCE->HasFont( uFontId ) 
		|| !m_hCanvasDC 
		|| m_hFontOrigin ) {
		assert( FALSE );
		return;
	}
	const FontObject* pFontObj = NULL;
	
	pFontObj = FONTDEPOSITORY_INSTANCE->GetFontObj( uFontId );
	m_hFontOrigin = (HFONT)::SelectObject( m_hCanvasDC, pFontObj->GetHFONT() );
	m_uCurFontId = uFontId;
}

BOOL HMEditorCanvas::SetViewLTOriginInCanvas( POINT ptInCanvas ) {
	if ( ptInCanvas.x < 0 || ptInCanvas.y < 0 )
		return FALSE;
	RECT rcViewInWnd;
	RECT rcViewInCanvas;
	unsigned int uWidthView;
	unsigned int uHeightView;
	
	m_pEditorView->GetRect( rcViewInWnd );
	if ( ( rcViewInWnd.left > rcViewInWnd.right )
	|| ( rcViewInWnd.top > rcViewInWnd.bottom ) )
		return FALSE;
	uWidthView = ( rcViewInWnd.right - rcViewInWnd.left );
	uHeightView = ( rcViewInWnd.bottom - rcViewInWnd.top );
	if ( ptInCanvas.x + uWidthView > m_sizeCanvas.cx ) {
		assert( FALSE );
		return FALSE;
	}
	if ( ptInCanvas.y + uHeightView > m_sizeCanvas.cy ) {
		assert( FALSE );
		return FALSE;
	}
	if ( 0 == memcmp( &m_ptViewLTOriginInCanvas, &ptInCanvas, sizeof(POINT) ) )
		return TRUE;

	m_ptViewLTOriginInCanvas = ptInCanvas;

	assert( m_ptViewLTOriginInCanvas.x + uWidthView <= m_sizeCanvas.cx );
	assert( m_ptViewLTOriginInCanvas.y + uHeightView <= m_sizeCanvas.cy );

	// add dirty area.
	if ( !_RectWnd2Canvas( rcViewInWnd, rcViewInCanvas ) ) {
		assert( FALSE );	
		return FALSE;
	}
	_AddDirtyArea( rcViewInCanvas );

	// notify
	Notify( HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS );
	
	return TRUE;
}

BOOL HMEditorCanvas::PointCanvas2Client( const POINT& ptInCanvas, POINT& ptInClient ) {
	return _PointCanvas2Client( ptInCanvas, ptInClient );
}

void HMEditorCanvas::GrowToCover( unsigned int uWidthNeed, unsigned int uHeightNeed ) {
	if ( ( uWidthNeed <= (unsigned int)m_sizeCanvas.cx )
		&& ( uHeightNeed <= (unsigned int)m_sizeCanvas.cy ) )
		return;
	SIZE sizeCanvasNew;

	sizeCanvasNew = m_sizeCanvas;
	if ( uWidthNeed > (unsigned int)sizeCanvasNew.cx )
		sizeCanvasNew.cx = uWidthNeed;
	if ( uHeightNeed > (unsigned int)sizeCanvasNew.cy )
		sizeCanvasNew.cy = uHeightNeed;
	_SetCanvasSize( sizeCanvasNew );
}

BOOL HMEditorCanvas::PointClient2Canvas( const POINT& ptInClient, POINT& ptInCanvas ) {
	return _PointClient2Canvas( ptInClient, ptInCanvas );
}

BOOL HMEditorCanvas::RectCanvas2Wnd( const RECT& rectInCanvas, RECT& rectInWnd ) {
	return _RectCanvas2Wnd( rectInCanvas, rectInWnd );
}

BOOL HMEditorCanvas::RectWnd2Canvas( const RECT& rectInWnd, RECT& rectInCanvas ) {
	return _RectWnd2Canvas( rectInWnd, rectInCanvas );
}

void HMEditorCanvas::_AddDirtyArea( const RECT& rectDirtyArea ) {
	if ( !IsAvaliableRect( rectDirtyArea ) )
		return;
	RECT* pDirtyArea = new RECT();
	memcpy( pDirtyArea, &rectDirtyArea, sizeof(RECT) );
	m_containerDirtyArea.push_back( pDirtyArea ); 
}

BOOL HMEditorCanvas::DrawText( LPCTSTR lpString, int nCount, LPRECT lpRect, UINT uFormat, BOOL bUpdate2View ) {
	RECT rcDest;

	if ( !::DrawText( m_hCanvasDC, lpString, nCount, lpRect, uFormat ) )
		return FALSE;
	if ( DT_CALCRECT & uFormat )
		return TRUE;

	if ( _IntersectViewArea( &rcDest, lpRect ) ) {
		if ( bUpdate2View ) {
			_UpdateRect2View( rcDest );
		} else {
			_AddDirtyArea( rcDest );
		}
	}

	return TRUE;
}

BOOL HMEditorCanvas::FillRect( const RECT& rect, COLORREF clr, BOOL bUpdate2View ) {
	HBRUSH hBrush;
	RECT rcDest;
	
	hBrush = ::CreateSolidBrush( clr );
	::FillRect( m_hCanvasDC, &rect, hBrush );
	::DeleteObject( hBrush );
	
	if ( _IntersectViewArea( &rcDest, &rect ) ) {
		if ( bUpdate2View ) {
			_UpdateRect2View( rcDest );
		} else {
			_AddDirtyArea( rcDest );
		}
	}

	return TRUE;
}

BOOL HMEditorCanvas::DrawRectFrame( const RECT& rect, COLORREF clr, BOOL bUpdate2View ) {
	LOGPEN lPen;
	HPEN hPen, hPenOld;
	RECT rcDest;
	POINT pt;
	
	pt.x = 1;
	pt.y = 0;
	lPen.lopnColor = clr;
	lPen.lopnWidth = pt;
	lPen.lopnStyle = PS_SOLID;
	hPen = ::CreatePenIndirect( &lPen );
	hPenOld = ( HPEN )::SelectObject( m_hCanvasDC, hPen );
	::MoveToEx( m_hCanvasDC, rect.left, rect.top, NULL );
	::LineTo( m_hCanvasDC, rect.left, rect.bottom );
	::LineTo( m_hCanvasDC, rect.right, rect.bottom );
	::LineTo( m_hCanvasDC, rect.right, rect.top );
	::LineTo( m_hCanvasDC, rect.left, rect.top );
	::SelectObject( m_hCanvasDC, hPenOld );
	::DeleteObject( hPen );

	if ( _IntersectViewArea( &rcDest, &rect ) ) {
		if ( bUpdate2View ) {
			_UpdateRect2View( rcDest );
		} else {
			_AddDirtyArea( rcDest );
		}
	}

	return TRUE;
}

BOOL HMEditorCanvas::DrawImage( Gdiplus::Image* pImage, RECT& rcInCanvas, BOOL bUpdate2View ) {
	if ( !pImage )
		return FALSE;
	int nWidth;
	int nHeight;
	RECT rcDest;

	nWidth = rcInCanvas.right - rcInCanvas.left;
	nHeight = rcInCanvas.bottom - rcInCanvas.top;
	Gdiplus::Graphics graphics( m_hCanvasDC );
	graphics.DrawImage( pImage, rcInCanvas.left, rcInCanvas.top, nWidth, nHeight );
	
	if ( _IntersectViewArea( &rcDest, &rcInCanvas ) ) {
		if ( bUpdate2View ) {
			_UpdateRect2View( rcDest );
		} else {
			_AddDirtyArea( rcDest );
		}
	}
	
	return TRUE;
}

BOOL HMEditorCanvas::BitBlt( const RECT& rcInCanvas, HDC hDCSrc, int nXSrc, int nYSrc, BOOL bUpdate2View ) {
	RECT rcDest;

	::BitBlt( m_hCanvasDC, rcInCanvas.left, rcInCanvas.top
		, ( rcInCanvas.right - rcInCanvas.left ), ( rcInCanvas.bottom - rcInCanvas.top ), hDCSrc, nXSrc, nYSrc, SRCCOPY );
	
	if ( _IntersectViewArea( &rcDest, &rcInCanvas ) ) {
		if ( bUpdate2View ) {
			_UpdateRect2View( rcDest );
		} else {
			_AddDirtyArea( rcDest );
		}
	}

	return TRUE;
}

BOOL HMEditorCanvas::StretchBlt( const RECT& rcInCanvas, HDC hDCSrc, int nXSrc, int nYSrc, int nWidthSrc, int nHeightSrc, BOOL bUpdate2View ) {
	RECT rcDest;
	
	::StretchBlt( m_hCanvasDC, rcInCanvas.left, rcInCanvas.top, ( rcInCanvas.right - rcInCanvas.left ), ( rcInCanvas.bottom - rcInCanvas.top )
		, hDCSrc, nXSrc, nYSrc, nWidthSrc, nHeightSrc, SRCCOPY );
	
	if ( _IntersectViewArea( &rcDest, &rcInCanvas ) ) {
		if ( bUpdate2View ) {
			_UpdateRect2View( rcDest );
		} else {
			_AddDirtyArea( rcDest );
		}
	}
	
	return TRUE;
}

BOOL HMEditorCanvas::BitBlt( const RECT& rcInCanvas, HBITMAP hBitmap, BOOL bUpdate2View) {
	if ( !hBitmap )
		return FALSE;
	HDC hDC;
	HDC hMemDC;
	HBITMAP hBitmapOld;
	RECT rcDest;

	hDC = ::GetDC( NULL );
	hMemDC = ::CreateCompatibleDC( hDC );
	hBitmapOld = (HBITMAP)::SelectObject( hMemDC, hBitmap );
	::BitBlt( m_hCanvasDC, rcInCanvas.left, rcInCanvas.top, ( rcInCanvas.right - rcInCanvas.left ), ( rcInCanvas.bottom - rcInCanvas.top ), hMemDC, 0, 0, SRCCOPY );
	::SelectObject( hMemDC, hBitmapOld );
	::DeleteDC( hMemDC );
	::ReleaseDC( NULL, hDC );
	
	if ( _IntersectViewArea( &rcDest, &rcInCanvas ) ) {
		if ( bUpdate2View ) {
			_UpdateRect2View( rcDest );
		} else {
			_AddDirtyArea( rcDest );
		}
	}
	
	return TRUE;
}

BOOL HMEditorCanvas::StretchBlt( const RECT& rcInCanvas, HBITMAP hBitmap, const SIZE& sizeBitmapRaw, BOOL bUpdate2View ) {
	if ( !hBitmap )
		return FALSE;
	if ( ( ( rcInCanvas.right - rcInCanvas.left ) == sizeBitmapRaw.cx )
	&& ( ( rcInCanvas.bottom - rcInCanvas.top ) == sizeBitmapRaw.cy ) )
		return BitBlt( rcInCanvas, hBitmap, bUpdate2View );
	HDC hDC;
	HDC hMemDC;
	HBITMAP hBitmapOld;
	RECT rcDest;

	hDC = ::GetDC( NULL );
	hMemDC = ::CreateCompatibleDC( hDC );
	hBitmapOld = (HBITMAP)::SelectObject( hMemDC, hBitmap );
	::StretchBlt( m_hCanvasDC, rcInCanvas.left, rcInCanvas.top, ( rcInCanvas.right - rcInCanvas.left ), ( rcInCanvas.bottom - rcInCanvas.top ), hMemDC, 0, 0, sizeBitmapRaw.cx, sizeBitmapRaw.cy, SRCCOPY );
	::SelectObject( hMemDC, hBitmapOld );
	::DeleteDC( hMemDC );
	::ReleaseDC( NULL, hDC );

	if ( _IntersectViewArea( &rcDest, &rcInCanvas ) ) {
		if ( bUpdate2View ) {
			_UpdateRect2View( rcDest );
		} else {
			_AddDirtyArea( rcDest );
		}
	}

	return TRUE;
}

BOOL HMEditorCanvas::InvertRect( const RECT& rcInCanvas, BOOL bUpdate2View ) {
	BOOL bRet = FALSE;
	RECT rcDest;
	
	bRet = ::InvertRect( m_hCanvasDC, &rcInCanvas );
	//
	if ( _IntersectViewArea( &rcDest, &rcInCanvas ) ) {
		if ( bUpdate2View ) {
			_UpdateRect2View( rcDest );
		} else {
			_AddDirtyArea( rcDest );
		}
	}

	return bRet;
}

BOOL HMEditorCanvas::_GetRectViewInCanvas( RECT& rectViewInCanvas ) {
	if ( !m_pEditorView ) return FALSE;
	RECT rectViewInWnd;

	m_pEditorView->GetRect( rectViewInWnd );
	::SetRect( &rectViewInCanvas, 
		m_ptViewLTOriginInCanvas.x, 
		m_ptViewLTOriginInCanvas.y, 
		m_ptViewLTOriginInCanvas.x + (rectViewInWnd.right - rectViewInWnd.left), 
		m_ptViewLTOriginInCanvas.y + (rectViewInWnd.bottom - rectViewInWnd.top) );
	return TRUE;
}

BOOL HMEditorCanvas::_IsInViewArea( const RECT& rectInCanvas ) {
	RECT rcTmp;
	RECT rectViewInCanvas;

	_GetRectViewInCanvas( rectViewInCanvas );
	return ( ::IntersectRect( &rcTmp, &rectInCanvas, &rectViewInCanvas ) != 0 );
}

BOOL HMEditorCanvas::_IntersectViewArea( LPRECT lprcDst, const RECT *lprcSrc ) {
	RECT rectViewInCanvas;

	_GetRectViewInCanvas( rectViewInCanvas );
	return ( ::IntersectRect( lprcDst, lprcSrc, &rectViewInCanvas ) != 0 );
}

BOOL HMEditorCanvas::_UpdateMemBitmap( const SIZE& newMemBitmapSize ) {
	assert( (newMemBitmapSize.cx >= 0) && (newMemBitmapSize.cy >= 0) );
	if ( ( newMemBitmapSize.cx <= 0 ) || ( newMemBitmapSize.cy <= 0 ) )
		return FALSE;
	if ( !m_hCanvasDC ) return FALSE;
	HDC hRealDC;
	HDC hMemDCTmp;
	HBITMAP hBitmapMemNew, hBitmapMemOld, hBitmapMemLast, hBitmapTmp;
	RECT rcBK;
	HBRUSH hBrushBK;
	HWND hWndDeskTop;

	hWndDeskTop = ::GetDesktopWindow();
	hRealDC = ::GetDC( hWndDeskTop );
	CFuncPack fpkReleaseRealDC( ::ReleaseDC, hWndDeskTop, hRealDC );
	hMemDCTmp = ::CreateCompatibleDC( hRealDC );
	CFuncPack fpkDelMemDCTmp( ::DeleteDC, hMemDCTmp );
	hBitmapMemNew = ::CreateCompatibleBitmap( hRealDC, newMemBitmapSize.cx, newMemBitmapSize.cy );
	if ( !hBitmapMemNew ) {
		TCHAR szMsg[ 200 ];
		_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("error: create compatible bitmap failed! cx:%d, cy:%d\n"), newMemBitmapSize.cx, newMemBitmapSize.cy );
		::OutputDebugString( szMsg );
		return FALSE; // may be newMemBitmapSize is out of range limited.
	}
	hBitmapMemOld = (HBITMAP)::SelectObject( hMemDCTmp, hBitmapMemNew );

	// fill new memory bitmap background.
	hBrushBK = ::CreateSolidBrush( m_clrBK );
	::SetRect( &rcBK, 0,0, newMemBitmapSize.cx, newMemBitmapSize.cy );
	::FillRect( hMemDCTmp, &rcBK, hBrushBK );
	::DeleteObject( hBrushBK );
	// copy old content to new memory bitmap.
	if ( m_hCanvasBitmap )
		::BitBlt( hMemDCTmp, 0, 0, min( m_sizeMemBitmap.cx, newMemBitmapSize.cx ), min( m_sizeMemBitmap.cy, newMemBitmapSize.cy ), m_hCanvasDC, 0, 0, SRCCOPY );
	hBitmapTmp = (HBITMAP)::SelectObject( hMemDCTmp, hBitmapMemOld );
	assert( hBitmapTmp == hBitmapMemNew );
	//
	hBitmapMemLast = (HBITMAP)::SelectObject( m_hCanvasDC, hBitmapMemNew );
	if ( m_hCanvasBitmap ) {
		assert( m_hCanvasBitmap == hBitmapMemLast );
		::DeleteObject( m_hCanvasBitmap );
	} else {
		m_hCanvasBitmapOld = hBitmapMemLast;
	}

	//
	m_hCanvasBitmap = hBitmapMemNew;
	m_sizeMemBitmap = newMemBitmapSize;

	return TRUE;
}

void HMEditorCanvas::_SetCanvasSize( const SIZE& newCanvasSize ) {
	m_sizeCanvas = newCanvasSize;
	if ( ( m_sizeCanvas.cx > m_sizeMemBitmap.cx ) || ( m_sizeCanvas.cy > m_sizeMemBitmap.cy ) ) {
		SIZE newSize;

		// round up to 64-pixel multiples to reduce bitmap reallocation while resizing.
		newSize.cx = ( ( m_sizeCanvas.cx + 63 ) / 64 ) * 64;
		newSize.cy = ( ( m_sizeCanvas.cy + 63 ) / 64 ) * 64;

		_UpdateMemBitmap( newSize );
	} else if ( ( m_sizeCanvas.cx < m_sizeMemBitmap.cx * 3/4 ) || ( m_sizeCanvas.cy < m_sizeMemBitmap.cy * 3/4 ) ) {
		SIZE newSize;

		// round up to 64-pixel multiples; skip rebuild when it stays in the same band as current bitmap.
		newSize.cx = ( ( m_sizeCanvas.cx + 63 ) / 64 ) * 64;
		newSize.cy = ( ( m_sizeCanvas.cy + 63 ) / 64 ) * 64;
		if ( ( newSize.cx != m_sizeMemBitmap.cx ) || ( newSize.cy != m_sizeMemBitmap.cy ) ) {
			_UpdateMemBitmap( newSize );
		}
	}

	Notify( HMEDITORCANVAS_EVENT_CANVASSIZE );
}

void HMEditorCanvas::_EraseCanvasBK() {
	RECT rcCanvas;
	
	::SetRect( &rcCanvas, 0, 0, m_sizeCanvas.cx, m_sizeCanvas.cy ); //
	_EraseCanvasBK( rcCanvas );
}

void HMEditorCanvas::_EraseCanvasBK( const RECT& rectInCanvas ) {
	HBRUSH hBrushBK;
	
	hBrushBK = ::CreateSolidBrush( m_clrBK );
	::FillRect( m_hCanvasDC, &rectInCanvas, hBrushBK );
	::DeleteObject( hBrushBK );
}

BOOL HMEditorCanvas::_GetAllDirtyAreaUnionRect( RECT& rectUnionDirty ) const {
	RECT rectUnionLast;
	RECT rectUnionNew;
	rect_container_type::const_iterator c_itDA, c_iendDA;
	
	::memset( &rectUnionLast, 0, sizeof(RECT) );
	::memset( &rectUnionNew, 0, sizeof(RECT) );
	c_iendDA = m_containerDirtyArea.end();
	for ( c_itDA = m_containerDirtyArea.begin(); c_itDA<c_iendDA; ++c_itDA ) {
		if ( !UnionRect( &rectUnionNew, &rectUnionLast, (*c_itDA) ) )
			continue;
		rectUnionLast = rectUnionNew;
	}
	
	rectUnionDirty = rectUnionNew;
	return TRUE;
}

void HMEditorCanvas::_UpdateDirtyAreaRecords( const RECT& rcInCanvasUpdated ) {
	rect_container_type::iterator itDA;
	unsigned int uIndex = 0;
	RECT* pRect = NULL;
	RECT rcDest;
	RECT rcViewInCanvas;
	
	if ( !_GetRectViewInCanvas( rcViewInCanvas ) )
		return;
	uIndex = 0;
	while ( (itDA = m_containerDirtyArea.begin()+uIndex) < m_containerDirtyArea.end() ) 
	{
		pRect = *itDA;
		if ( !IsAvaliableRect( *pRect ) ) {
			delete pRect;
			m_containerDirtyArea.erase( itDA );
			continue;
		}
		if ( !::IntersectRect( pRect, pRect, &rcViewInCanvas ) ) {
			uIndex++;
			continue;
		}
		if ( ::IntersectRect( &rcDest, pRect, &rcInCanvasUpdated ) ) {
			if ( memcmp( &rcDest, pRect, sizeof(RECT) ) == 0 ) {
				delete pRect;
				m_containerDirtyArea.erase( itDA );
				continue;
			}
		}
		uIndex++;
	}
	
}

void HMEditorCanvas::_ClearAllDirtyArea() {
	rect_container_type::iterator itDA, iendDA;
	RECT* pRect = NULL;

	iendDA = m_containerDirtyArea.end();
	for ( itDA = m_containerDirtyArea.begin(); itDA<iendDA; ++itDA ) {
		pRect = (*itDA);
		delete pRect;
		pRect = NULL;
	}
	m_containerDirtyArea.clear();
	assert( m_containerDirtyArea.size() == 0 );
}

void HMEditorCanvas::UpdateCanvas2View() {
	if ( !m_pEditorView ) return;
	HWND hWndView;
	HDC hDC;

	hWndView = m_pEditorView->GetHWND();
	if ( !hWndView ) return;   // not attached: GetDC(NULL) would target the whole screen
	hDC = ::GetDC( hWndView );

	_UpdateCanvas2View( hDC );

	::ReleaseDC( hWndView, hDC );
}

void HMEditorCanvas::UpdateCanvas2View( HDC hDC ) {
	_UpdateCanvas2View( hDC );
}

BOOL HMEditorCanvas::_UpdateCanvas2View( HDC hDC ) {
	RECT rcNeedUpdate;
	RECT rectUnionDirty;
	RECT rectViewInCanvas;
	BOOL bRes;

	if ( !_GetRectViewInCanvas( rectViewInCanvas ) )
		return FALSE;
	if ( !_GetAllDirtyAreaUnionRect( rectUnionDirty ) )
		return FALSE;
	if ( !::IntersectRect( &rcNeedUpdate, &rectUnionDirty, &rectViewInCanvas ) )
		return FALSE;

	bRes = _UpdateRect2View( hDC, rcNeedUpdate );
	
	return bRes;
}


void HMEditorCanvas::UpdateRect2View( HDC hDC, const RECT& rectInWnd ) {
	RECT rectInCanvas;

	if ( !_RectWnd2Canvas( rectInWnd, rectInCanvas ) )
		return;
	
	_UpdateRect2View( hDC, rectInCanvas );
}

BOOL HMEditorCanvas::_UpdateRect2View( const RECT& rectInCanvas ) {
	if ( !m_pEditorView ) return FALSE;
	HWND hWndView;
	HDC hDC;
	BOOL bRes;

	hWndView = m_pEditorView->GetHWND();
	if ( !hWndView ) return FALSE;   // not attached: GetDC(NULL) would target the whole screen
	hDC = ::GetDC( hWndView );
	
	bRes = _UpdateRect2View( hDC, rectInCanvas );
	
	::ReleaseDC( hWndView, hDC );

	return bRes;
}

void HMEditorCanvas::_Notify( event_id_type idEvent, LPARAM pEventParam, LPARAM pEventParam2 ) {
	Notify( idEvent, pEventParam, pEventParam2 );
}

BOOL HMEditorCanvas::_UpdateRect2View( HDC hDC, const RECT& rectInCanvas ) {
	if ( !m_pEditorView ) return FALSE;
	RECT rcRectInWnd;
	RECT rcViewInWnd;
	RECT rectViewInCanvas;

	//
	if ( m_uFlag & HMECFLAG_STOP_UPDATECANVAS2VIEW ) {
		return FALSE;
	}

	//
	m_pEditorView->GetRect( rcViewInWnd );
	_GetRectViewInCanvas( rectViewInCanvas );
	if ( !_IsEqualSize( rcViewInWnd, rectViewInCanvas ) ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !_RectCanvas2Wnd( rectInCanvas, rcRectInWnd ) )
		return FALSE;
	Notify( HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_BEGIN );
	CMemFuncPack mfpkNotify( this, &HMEditorCanvas::_Notify, (event_id_type)HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_END, (LPARAM)hDC, (LPARAM)(&rcRectInWnd) );
	
	::BitBlt( hDC, rcRectInWnd.left, rcRectInWnd.top, (rcRectInWnd.right - rcRectInWnd.left), ( rcRectInWnd.bottom - rcRectInWnd.top ),
		m_hCanvasDC, rectInCanvas.left, rectInCanvas.top, SRCCOPY );

	// after draw content to view, so need clear the dirty area which been updated.
	_UpdateDirtyAreaRecords( rectInCanvas );
	
	return TRUE;
}

BOOL HMEditorCanvas::_RectCanvas2Wnd( const RECT& rectInCanvas, RECT& rectInWnd ) {
	if ( !m_pEditorView ) return FALSE;
	RECT rcCalc;
	RECT rcViewInWnd;
	
	//
	m_pEditorView->GetRect( rcViewInWnd );
	rcCalc.left = rcViewInWnd.left + ( rectInCanvas.left - m_ptViewLTOriginInCanvas.x );
	rcCalc.right = rcCalc.left + ( rectInCanvas.right - rectInCanvas.left );
	rcCalc.top = rcViewInWnd.top + ( rectInCanvas.top - m_ptViewLTOriginInCanvas.y );
	rcCalc.bottom = rcCalc.top + ( rectInCanvas.bottom - rectInCanvas.top );
	
	//
	rectInWnd = rcCalc;
	return TRUE;
}

BOOL HMEditorCanvas::_RectWnd2Canvas( const RECT& rectInWnd, RECT& rectInCanvas ) {
	if ( !m_pEditorView ) return FALSE;
	RECT rcCalc;
	RECT rcViewInWnd;
	
	//
	m_pEditorView->GetRect( rcViewInWnd );
	rcCalc.left = m_ptViewLTOriginInCanvas.x + ( rectInWnd.left - rcViewInWnd.left );
	rcCalc.right = rcCalc.left + ( rectInWnd.right - rectInWnd.left );
	rcCalc.top = m_ptViewLTOriginInCanvas.y + ( rectInWnd.top - rcViewInWnd.top );
	rcCalc.bottom = rcCalc.top + ( rectInWnd.bottom - rectInWnd.top );
	
	//
	rectInCanvas = rcCalc;
	return TRUE;
}

BOOL HMEditorCanvas::_PointCanvas2Client( const POINT& ptInCanvas, POINT& ptInClient ) {
	if ( !m_pEditorView ) return FALSE;
	POINT ptCalc;
	RECT rcViewInWnd;

	m_pEditorView->GetRect( rcViewInWnd );
	ptCalc.x = rcViewInWnd.left + ( ptInCanvas.x - m_ptViewLTOriginInCanvas.x );
	ptCalc.y = rcViewInWnd.top + ( ptInCanvas.y - m_ptViewLTOriginInCanvas.y );
	//
	ptInClient = ptCalc;
	return TRUE;
}

BOOL HMEditorCanvas::_PointClient2Canvas( const POINT& ptInClient, POINT& ptInCanvas ) {
	if ( !m_pEditorView ) return FALSE;
	POINT ptCalc;
	RECT rcViewInWnd;
	
	m_pEditorView->GetRect( rcViewInWnd );
	ptCalc.x = m_ptViewLTOriginInCanvas.x + ( ptInClient.x - rcViewInWnd.left );
	ptCalc.y = m_ptViewLTOriginInCanvas.y + ( ptInClient.y - rcViewInWnd.top );

	//
	ptInCanvas = ptCalc;
	return TRUE;
}

BOOL HMEditorCanvas::_IsEqualSize( const RECT& lhRect, const RECT& rhRect ) {
	return ( ( lhRect.right - lhRect.left ) == ( rhRect.right - rhRect.left ) )
		&& ( ( lhRect.bottom - lhRect.top ) == ( rhRect.bottom - rhRect.top ) );
}

BOOL IsAvaliableRect( const RECT& rect ) {
	return (rect.bottom > rect.top) && (rect.right > rect.left);
}
