#include "stdafx.h"
#include "ChatList.h"
#include <assert.h>

// ------------------------------------------------------------------ palette
// a light, WeChat-like chat surface. Every value is a plain RGB so the host
// can repaint its own chrome in the same tones.
#define CLR_BK              RGB( 247, 248, 249 )
#define CLR_PEER_BUBBLE     RGB( 255, 255, 255 )
#define CLR_PEER_EDGE       RGB( 236, 238, 241 )   // hairline so the white bubble reads on the grey surface
#define CLR_SELF_BUBBLE     RGB( 149, 236, 105 )
#define CLR_SYSTEM          RGB( 153, 157, 164 )
#define CLR_NAME            RGB( 120, 124, 132 )
#define CLR_TEXT            RGB( 32, 34, 36 )
#define CLR_AVATAR_PEER     RGB( 92, 140, 218 )
#define CLR_AVATAR_SELF     RGB( 96, 184, 116 )

// ------------------------------------------------------------------ metrics ( 96-dpi raw px )
#define CL_MARGIN_X         ( 14 )
#define CL_AVATAR           ( 36 )
#define CL_AVATAR_GAP       ( 10 )
#define CL_PAD_H            ( 12 )
#define CL_PAD_V            ( 8 )
#define CL_CORNER           ( 8 )
#define CL_MSG_GAP          ( 12 )
#define CL_NAME_H           ( 17 )
#define CL_MAX_PCT          ( 78 )
#define CL_WHEEL_STEP       ( 64 )
#define CL_IMG_MAX          ( 240 )
#define CL_TEXT_H           ( -17 )
#define CL_NAME_TEXT_H      ( -12 )
// scrollbar indicator ( 96-dpi raw px / ms )
#define CL_SBAR_W           ( 6 )
#define CL_SBAR_INSET       ( 3 )
#define CL_SBAR_MIN_LEN     ( 30 )
#define CL_SBAR_HIDE_MS     ( 900 )   // idle before the fade starts
#define CL_SBAR_TICK_MS     ( 30 )    // fade step period
#define CL_SBAR_FADE_STEP   ( 24 )    // alpha per tick, ~320ms for the whole fade
#define CLR_SBAR            RGB( 150, 156, 164 )

// ------------------------------------------------------------------ ctor

CChatList::CChatList()
: m_hWnd( NULL )
, m_nDpi( 96 )
, m_nContentH( 0 )
, m_nScrollTop( 0 )
, m_bStick( TRUE )
, m_hFontText( NULL )
, m_hFontName( NULL )
, m_nSbarAlpha( 0 )
, m_dwSbarLast( 0 )
, m_bSbarDrag( FALSE )
, m_nSbarDragOff( 0 ) {
	::SetRect( &m_rcView, 0, 0, 0, 0 );
}

CChatList::~CChatList() {
	Clear();
	_DestroyFonts();
}

void CChatList::Attach( HWND hWnd ) {
	assert( hWnd );
	m_hWnd = hWnd;
	_CreateFonts();
}

void CChatList::SetDpi( int nDpi ) {
	if ( nDpi <= 0 )
		nDpi = 96;
	if ( nDpi == m_nDpi )
		return;
	m_nDpi = nDpi;
	_DestroyFonts();
	_CreateFonts();
	_MeasureAll();
	_Invalidate();
}

void CChatList::Move( int x, int y, int nW, int nH ) {
	RECT rcOld = m_rcView;
	BOOL bWasStick = m_bStick;

	::SetRect( &m_rcView, x, y, x + nW, y + nH );
	// the wrap width follows the view: re-measure, keep the reader where they were
	if ( ( rcOld.right - rcOld.left ) != nW )
		_MeasureAll();
	_ClampScroll();
	// a reader at the bottom stays at the bottom through a resize ( the input
	// card growing shrinks the view: the max scroll grows with it )
	if ( bWasStick )
		m_nScrollTop = _MaxScroll();
	m_bStick = ( m_nScrollTop >= _MaxScroll() );
	_Invalidate();
}

void CChatList::_CreateFonts() {
	LOGFONT lf;

	_DestroyFonts();
	memset( &lf, 0, sizeof( LOGFONT ) );
	lf.lfCharSet = DEFAULT_CHARSET;
	lf.lfHeight = _Px( CL_TEXT_H );
	lf.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lf.lfFaceName, _T("Microsoft YaHei") );
	m_hFontText = ::CreateFontIndirect( &lf );

	memset( &lf, 0, sizeof( LOGFONT ) );
	lf.lfCharSet = DEFAULT_CHARSET;
	lf.lfHeight = _Px( CL_NAME_TEXT_H );
	lf.lfQuality = CLEARTYPE_QUALITY;
	_tcscpy_s( lf.lfFaceName, _T("Microsoft YaHei") );
	m_hFontName = ::CreateFontIndirect( &lf );
}

void CChatList::_DestroyFonts() {
	if ( m_hFontText ) { ::DeleteObject( m_hFontText ); m_hFontText = NULL; }
	if ( m_hFontName ) { ::DeleteObject( m_hFontName ); m_hFontName = NULL; }
}

void CChatList::Clear() {
	msg_container_type::iterator it, iend;

	m_nSbarAlpha = 0;
	m_bSbarDrag = FALSE;
	if ( m_hWnd )
		::KillTimer( m_hWnd, TIMERID_SBAR );
	iend = m_containerMsgs.end();
	for ( it = m_containerMsgs.begin(); it != iend; ++it )
		delete *it;
	m_containerMsgs.clear();
	m_nContentH = 0;
	m_nScrollTop = 0;
	m_bStick = TRUE;
	_Invalidate();
}

// ------------------------------------------------------------------ append

void CChatList::AppendText( ESender eSender, const TCHAR* szName, const TCHAR* szTime, const TCHAR* szText ) {
	CMessage* pMsg = new CMessage();

	pMsg->eSender = eSender;
	if ( szName ) pMsg->strName = szName;
	if ( szTime ) pMsg->strTime = szTime;
	if ( szText ) pMsg->strText = szText;
	m_containerMsgs.push_back( pMsg );
	_MeasureAll();
	// stick to the bottom only if the reader was already there
	if ( m_bStick )
		m_nScrollTop = _MaxScroll();
	else
		_ClampScroll();
	_ShowScrollbar();
	_Invalidate();
}

void CChatList::AppendImage( ESender eSender, const TCHAR* szName, const TCHAR* szTime, const TCHAR* szPath ) {
	if ( !szPath || !szPath[ 0 ] )
		return;
	Gdiplus::Image* pImage = Gdiplus::Image::FromFile( szPath );
	if ( !pImage || pImage->GetLastStatus() != Gdiplus::Ok ) {
		delete pImage;
		return;
	}
	CMessage* pMsg = new CMessage();

	pMsg->eSender = eSender;
	if ( szName ) pMsg->strName = szName;
	if ( szTime ) pMsg->strTime = szTime;
	pMsg->pImage = pImage;
	// clamp to ~240, never upscale ( the same rule the engine uses for inline pictures )
	int nMax = _Px( CL_IMG_MAX );
	pMsg->nImgW = (int)pImage->GetWidth();
	pMsg->nImgH = (int)pImage->GetHeight();
	if ( pMsg->nImgW > nMax || pMsg->nImgH > nMax ) {
		double dblFit = min( (double)nMax / pMsg->nImgW, (double)nMax / pMsg->nImgH );
		pMsg->nImgW = (int)( pMsg->nImgW * dblFit );
		pMsg->nImgH = (int)( pMsg->nImgH * dblFit );
	}
	m_containerMsgs.push_back( pMsg );
	_MeasureAll();
	if ( m_bStick )
		m_nScrollTop = _MaxScroll();
	else
		_ClampScroll();
	_ShowScrollbar();
	_Invalidate();
}

void CChatList::ScrollToBottom() {
	m_nScrollTop = _MaxScroll();
	m_bStick = TRUE;
	_ShowScrollbar();
	_Invalidate();
}

// ------------------------------------------------------------------ layout

int CChatList::_MaxScroll() const {
	int nViewH = m_rcView.bottom - m_rcView.top;
	return max( 0, m_nContentH - nViewH );
}

void CChatList::_ClampScroll() {
	if ( m_nScrollTop < 0 )
		m_nScrollTop = 0;
	int nMax = _MaxScroll();
	if ( m_nScrollTop > nMax )
		m_nScrollTop = nMax;
	m_bStick = ( m_nScrollTop >= nMax );
}

void CChatList::_Invalidate() {
	if ( !m_hWnd )
		return;
	if ( m_rcView.right <= m_rcView.left || m_rcView.bottom <= m_rcView.top )
		return;
	RECT rc = m_rcView;
	::InvalidateRect( m_hWnd, &rc, FALSE );
}

// ------------------------------------------------------------------ scrollbar

RECT CChatList::_StripRect() const {
	RECT rc = m_rcView;

	rc.right -= _Px( CL_SBAR_INSET );
	rc.left = rc.right - _Px( CL_SBAR_W );
	rc.top += _Px( 4 );
	rc.bottom -= _Px( 4 );
	return rc;
}

RECT CChatList::_ThumbRect() const {
	RECT rcTrack = _StripRect();
	int nTrackH = rcTrack.bottom - rcTrack.top;
	int nViewH = m_rcView.bottom - m_rcView.top;
	int nLen;
	int nMax = _MaxScroll();

	if ( nTrackH <= 0 || m_nContentH <= 0 )
		return rcTrack;
	// the thumb shows the viewport's share of the content
	nLen = ::MulDiv( nTrackH, nViewH, m_nContentH );
	if ( nLen < _Px( CL_SBAR_MIN_LEN ) )
		nLen = _Px( CL_SBAR_MIN_LEN );
	if ( nLen > nTrackH )
		nLen = nTrackH;
	rcTrack.top += ( nMax > 0 ) ? ::MulDiv( nTrackH - nLen, m_nScrollTop, nMax ) : 0;
	rcTrack.bottom = rcTrack.top + nLen;
	return rcTrack;
}

void CChatList::_InvalidateStrip() {
	RECT rc = _StripRect();

	::InflateRect( &rc, _Px( 2 ), _Px( 2 ) );
	::InvalidateRect( m_hWnd, &rc, FALSE );
}

void CChatList::_ShowScrollbar() {
	BOOL bWasShown;

	if ( !m_hWnd || m_nContentH <= ( m_rcView.bottom - m_rcView.top ) )
		return;
	bWasShown = ( m_nSbarAlpha > 0 );
	m_nSbarAlpha = 255;
	m_dwSbarLast = ::GetTickCount();
	::SetTimer( m_hWnd, TIMERID_SBAR, CL_SBAR_TICK_MS, NULL );
	if ( !bWasShown )
		_InvalidateStrip();
}

BOOL CChatList::OnLButtonDown( const POINT& ptClient ) {
	RECT rcThumb;

	if ( m_nContentH <= ( m_rcView.bottom - m_rcView.top ) )
		return FALSE;
	rcThumb = _ThumbRect();
	if ( !::PtInRect( &rcThumb, ptClient ) )
		return FALSE;
	m_bSbarDrag = TRUE;
	m_nSbarDragOff = ptClient.y - rcThumb.top;
	_ShowScrollbar();
	return TRUE;
}

void CChatList::OnMouseMove( const POINT& ptClient ) {
	RECT rcStrip = _StripRect();

	if ( m_bSbarDrag ) {
		RECT rcThumb = _ThumbRect();
		int nTrackH = rcStrip.bottom - rcStrip.top;
		int nLen = rcThumb.bottom - rcThumb.top;
		int nMax = _MaxScroll();
		int nSlack = nTrackH - nLen;
		int nTop = ptClient.y - m_nSbarDragOff;

		if ( nTop < rcStrip.top )
			nTop = rcStrip.top;
		if ( nTop > rcStrip.top + nSlack )
			nTop = rcStrip.top + nSlack;
		m_nScrollTop = ( nSlack > 0 ) ? ::MulDiv( nTop - rcStrip.top, nMax, nSlack ) : 0;
		_ClampScroll();
		_ShowScrollbar();
		_Invalidate();
		return;
	}
	// hovering the strip reveals the thumb without scrolling
	if ( ::PtInRect( &rcStrip, ptClient ) )
		_ShowScrollbar();
}

void CChatList::OnLButtonUp() {
	if ( !m_bSbarDrag )
		return;
	m_bSbarDrag = FALSE;
	m_dwSbarLast = ::GetTickCount();   // the fade clock restarts after a drag
}

void CChatList::OnTimer() {
	if ( m_nSbarAlpha <= 0 || m_nContentH <= ( m_rcView.bottom - m_rcView.top ) ) {
		m_nSbarAlpha = 0;
		::KillTimer( m_hWnd, TIMERID_SBAR );
		return;
	}
	if ( m_bSbarDrag || ( ::GetTickCount() - m_dwSbarLast ) < CL_SBAR_HIDE_MS )
		return;
	m_nSbarAlpha -= CL_SBAR_FADE_STEP;
	if ( m_nSbarAlpha <= 0 ) {
		m_nSbarAlpha = 0;
		::KillTimer( m_hWnd, TIMERID_SBAR );
	}
	_InvalidateStrip();
}

int CChatList::_MeasureRow( CMessage* pMsg ) {
	HDC hdc = ::GetDC( m_hWnd );
	HGDIOBJ hOld = NULL;
	int nRowH = 0;

	if ( !hdc )
		return 0;
	if ( pMsg->eSender == SENDER_SYSTEM ) {
		hOld = ::SelectObject( hdc, m_hFontName );
		RECT rc = { 0, 0, 0, 0 };
		::DrawText( hdc, pMsg->strText.c_str(), -1, &rc, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX );
		nRowH = ( rc.bottom - rc.top ) + _Px( 2 );
		::SelectObject( hdc, hOld );
		::ReleaseDC( m_hWnd, hdc );
		pMsg->nRowH = nRowH;
		return nRowH;
	}
	if ( pMsg->pImage ) {
		nRowH = _Px( CL_NAME_H ) + pMsg->nImgH + _Px( 2 * CL_PAD_V );
		pMsg->nRowH = nRowH;
		::ReleaseDC( m_hWnd, hdc );
		return nRowH;
	}
	// text: wrap at the 80% cap, the bubble hugs the measured rect
	int nAvail = ( m_rcView.right - m_rcView.left ) - 2 * _Px( CL_MARGIN_X );
	int nBubbleMax = ( nAvail - _Px( CL_AVATAR + CL_AVATAR_GAP ) ) * CL_MAX_PCT / 100;
	int nTextMax = nBubbleMax - 2 * _Px( CL_PAD_H );
	if ( nTextMax < _Px( 60 ) )
		nTextMax = _Px( 60 );
	hOld = ::SelectObject( hdc, m_hFontText );
	RECT rc = { 0, 0, nTextMax, 0 };
	::DrawText( hdc, pMsg->strText.c_str(), -1, &rc, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL );
	int nTextH = rc.bottom - rc.top;
	::SelectObject( hdc, hOld );
	::ReleaseDC( m_hWnd, hdc );
	nRowH = _Px( CL_NAME_H ) + nTextH + 2 * _Px( CL_PAD_V );
	pMsg->nRowH = nRowH;
	return nRowH;
}

void CChatList::_MeasureAll() {
	msg_container_type::iterator it, iend;

	m_nContentH = 0;
	iend = m_containerMsgs.end();
	for ( it = m_containerMsgs.begin(); it != iend; ++it ) {
		m_nContentH += _MeasureRow( *it );
		m_nContentH += _Px( CL_MSG_GAP );
	}
}

// ------------------------------------------------------------------ paint

static void _RoundRectPath( Gdiplus::GraphicsPath& path, const RECT& rc, int nCorner ) {
	int nD = nCorner * 2;

	if ( nD > rc.right - rc.left )
		nD = rc.right - rc.left;
	if ( nD > rc.bottom - rc.top )
		nD = rc.bottom - rc.top;
	if ( nD < 1 )
		nD = 1;
	path.AddArc( rc.left, rc.top, nD, nD, 180, 90 );
	path.AddArc( rc.right - nD, rc.top, nD, nD, 270, 90 );
	path.AddArc( rc.right - nD, rc.bottom - nD, nD, nD, 0, 90 );
	path.AddArc( rc.left, rc.bottom - nD, nD, nD, 90, 90 );
	path.CloseFigure();
}

static void _FillRoundRect( Gdiplus::Graphics& g, const RECT& rc, int nCorner, COLORREF clr ) {
	Gdiplus::GraphicsPath path;
	_RoundRectPath( path, rc, nCorner );
	Gdiplus::Color c( GetRValue( clr ), GetGValue( clr ), GetBValue( clr ) );
	Gdiplus::SolidBrush brush( c );
	g.FillPath( &brush, &path );
}

static void _FillRoundRect( Gdiplus::Graphics& g, const RECT& rc, int nCorner, const Gdiplus::Color& clr ) {
	Gdiplus::GraphicsPath path;
	_RoundRectPath( path, rc, nCorner );
	Gdiplus::SolidBrush brush( clr );
	g.FillPath( &brush, &path );
}

static void _DrawRoundEdge( Gdiplus::Graphics& g, const RECT& rc, int nCorner, COLORREF clr ) {
	Gdiplus::GraphicsPath path;
	_RoundRectPath( path, rc, nCorner );
	Gdiplus::Color c( GetRValue( clr ), GetGValue( clr ), GetBValue( clr ) );
	Gdiplus::Pen pen( c, 1.0f );
	g.DrawPath( &pen, &path );
}

void CChatList::_DrawRow( HDC hdc, const CMessage& msg, int nTop, const RECT& rcClip ) {
	int nViewW = m_rcView.right - m_rcView.left;
	int nMarginX = _Px( CL_MARGIN_X );
	int nAvatar = _Px( CL_AVATAR );
	int nAvatarGap = _Px( CL_AVATAR_GAP );
	int nPadH = _Px( CL_PAD_H );
	int nPadV = _Px( CL_PAD_V );
	int nCorner = _Px( CL_CORNER );
	int nNameH = _Px( CL_NAME_H );
	int nLeft = m_rcView.left + nMarginX;
	int nRight = m_rcView.right - nMarginX;
	BOOL bSelf = ( msg.eSender == SENDER_SELF );

	::SetBkMode( hdc, TRANSPARENT );

	if ( msg.eSender == SENDER_SYSTEM ) {
		HGDIOBJ hOld = ::SelectObject( hdc, m_hFontName );
		::SetTextColor( hdc, CLR_SYSTEM );
		RECT rc = { nLeft, nTop, nRight, nTop + msg.nRowH };
		::DrawText( hdc, msg.strText.c_str(), -1, &rc, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX | DT_VCENTER );
		::SelectObject( hdc, hOld );
		return;
	}

	Gdiplus::Graphics g( hdc );
	g.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
	g.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );
	// GDI+ owns the DC clip from here on: constrain the GDI+ side, and put the
	// GDI clip back for the DrawText calls below ( see the header comment )
	g.SetClip( Gdiplus::Rect( rcClip.left, rcClip.top, rcClip.right - rcClip.left, rcClip.bottom - rcClip.top ) );
	::IntersectClipRect( hdc, rcClip.left, rcClip.top, rcClip.right, rcClip.bottom );

	// avatar: a filled circle with the sender's initial
	RECT rcAvatar;
	if ( bSelf ) {
		rcAvatar.left = nRight - nAvatar;
		rcAvatar.right = nRight;
	} else {
		rcAvatar.left = nLeft;
		rcAvatar.right = nLeft + nAvatar;
	}
	rcAvatar.top = nTop + nNameH;
	rcAvatar.bottom = rcAvatar.top + nAvatar;
	{
		Gdiplus::Color clrAvatar( GetRValue( bSelf ? CLR_AVATAR_SELF : CLR_AVATAR_PEER ),
			GetGValue( bSelf ? CLR_AVATAR_SELF : CLR_AVATAR_PEER ),
			GetBValue( bSelf ? CLR_AVATAR_SELF : CLR_AVATAR_PEER ) );
		Gdiplus::SolidBrush brushAvatar( clrAvatar );
		g.FillEllipse( &brushAvatar, rcAvatar.left, rcAvatar.top, nAvatar, nAvatar );
	}
	{
		// the initial, centred in the circle
		TCHAR szInitial[ 2 ] = { _T(' '), _T('\0') };
		if ( !msg.strName.empty() )
			szInitial[ 0 ] = msg.strName[ 0 ];
		HGDIOBJ hOld = ::SelectObject( hdc, m_hFontName );
		::SetTextColor( hdc, RGB( 255, 255, 255 ) );
		::DrawText( hdc, szInitial, -1, &rcAvatar, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX | DT_VCENTER );
		::SelectObject( hdc, hOld );
	}

	// name + time above the bubble
	{
		HGDIOBJ hOld = ::SelectObject( hdc, m_hFontName );
		RECT rcName = { 0, nTop, 0, nTop + nNameH };
		if ( bSelf ) {
			rcName.left = nLeft;
			rcName.right = rcAvatar.left - nAvatarGap;
		} else {
			rcName.left = rcAvatar.right + nAvatarGap;
			rcName.right = nRight;
		}
		int nNameW = 0;
		if ( !msg.strName.empty() ) {
			::SetTextColor( hdc, CLR_NAME );
			SIZE size = { 0, 0 };
			::GetTextExtentPoint32( hdc, msg.strName.c_str(), (int)msg.strName.length(), &size );
			nNameW = size.cx;
		}
		if ( !msg.strTime.empty() ) {
			::SetTextColor( hdc, CLR_SYSTEM );
			if ( bSelf ) {
				RECT rcT = rcName;
				rcT.right -= nNameW + _Px( 8 );
				::DrawText( hdc, msg.strTime.c_str(), -1, &rcT, DT_RIGHT | DT_SINGLELINE | DT_NOPREFIX | DT_VCENTER );
			} else {
				RECT rcT = rcName;
				rcT.left += nNameW + _Px( 8 );
				::DrawText( hdc, msg.strTime.c_str(), -1, &rcT, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX | DT_VCENTER );
			}
		}
		if ( !msg.strName.empty() ) {
			::SetTextColor( hdc, CLR_NAME );
			RECT rcN = rcName;
			if ( bSelf )
				rcN.left = rcN.right - nNameW;
			else
				rcN.right = rcN.left + nNameW;
			::DrawText( hdc, msg.strName.c_str(), -1, &rcN, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX | DT_VCENTER );
		}
		::SelectObject( hdc, hOld );
	}

	int nBubbleTop = nTop + nNameH;

	// image row: the bubble hugs the picture
	if ( msg.pImage ) {
		int nW = msg.nImgW + 2 * nPadH;
		int nH = msg.nImgH + 2 * nPadV;
		RECT rcBubble;
		if ( bSelf ) {
			rcBubble.right = rcAvatar.left - nAvatarGap;
			rcBubble.left = rcBubble.right - nW;
		} else {
			rcBubble.left = rcAvatar.right + nAvatarGap;
			rcBubble.right = rcBubble.left + nW;
		}
		rcBubble.top = nBubbleTop;
		rcBubble.bottom = nBubbleTop + nH;
		_FillRoundRect( g, rcBubble, nCorner, bSelf ? CLR_SELF_BUBBLE : CLR_PEER_BUBBLE );
		if ( !bSelf )
			_DrawRoundEdge( g, rcBubble, nCorner, CLR_PEER_EDGE );
		Gdiplus::Rect rcDst( rcBubble.left + nPadH, rcBubble.top + nPadV, msg.nImgW, msg.nImgH );
		g.SetInterpolationMode( Gdiplus::InterpolationModeHighQualityBicubic );
		g.DrawImage( msg.pImage, rcDst );
		return;
	}

	// text row: measure the wrapped rect, then hug it
	int nAvail = nRight - nLeft;
	int nBubbleMax = ( nAvail - nAvatar - nAvatarGap ) * CL_MAX_PCT / 100;
	int nTextMax = nBubbleMax - 2 * nPadH;
	if ( nTextMax < _Px( 60 ) )
		nTextMax = _Px( 60 );
	HGDIOBJ hOldFont = ::SelectObject( hdc, m_hFontText );
	RECT rcText = { 0, 0, nTextMax, 0 };
	::DrawText( hdc, msg.strText.c_str(), -1, &rcText, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL );
	int nTextW = rcText.right - rcText.left;
	int nTextH = rcText.bottom - rcText.top;

	RECT rcBubble;
	int nBubbleW = nTextW + 2 * nPadH;
	int nBubbleH = nTextH + 2 * nPadV;
	if ( bSelf ) {
		rcBubble.right = rcAvatar.left - nAvatarGap;
		rcBubble.left = rcBubble.right - nBubbleW;
	} else {
		rcBubble.left = rcAvatar.right + nAvatarGap;
		rcBubble.right = rcBubble.left + nBubbleW;
	}
	rcBubble.top = nBubbleTop;
	rcBubble.bottom = nBubbleTop + nBubbleH;
	_FillRoundRect( g, rcBubble, nCorner, bSelf ? CLR_SELF_BUBBLE : CLR_PEER_BUBBLE );
	if ( !bSelf )
		_DrawRoundEdge( g, rcBubble, nCorner, CLR_PEER_EDGE );

	RECT rcDraw = rcBubble;
	::InflateRect( &rcDraw, -nPadH, -nPadV );
	::SetTextColor( hdc, CLR_TEXT );
	::DrawText( hdc, msg.strText.c_str(), -1, &rcDraw, DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL );
	::SelectObject( hdc, hOldFont );
}

void CChatList::OnPaint( HDC hdc, const RECT& rcPaint ) {
	if ( m_rcView.right <= m_rcView.left || m_rcView.bottom <= m_rcView.top )
		return;

	// the row clip is the view intersected with what actually needs repainting
	// ( GDI+ does not inherit the BeginPaint update region either ); only that
	// part of the surface is filled and only rows inside it are drawn
	RECT rcClip = m_rcView;
	if ( !::IntersectRect( &rcClip, &m_rcView, &rcPaint ) )
		::SetRect( &rcClip, 0, 0, 0, 0 );

	int nSaved = ::SaveDC( hdc );
	::IntersectClipRect( hdc, rcClip.left, rcClip.top, rcClip.right, rcClip.bottom );
	{
		HBRUSH hBrush = ::CreateSolidBrush( CLR_BK );
		::FillRect( hdc, &rcClip, hBrush );
		::DeleteObject( hBrush );
	}

	msg_container_type::iterator it, iend;
	int nTop = m_rcView.top - m_nScrollTop;

	iend = m_containerMsgs.end();
	for ( it = m_containerMsgs.begin(); it != iend; ++it ) {
		const CMessage& msg = *( *it );
		int nRowH = msg.nRowH;
		// only rows the repaint can show: a thumb-fade tick repaints a 6px strip,
		// it must not tessellate every bubble on the screen
		if ( nTop + nRowH >= rcClip.top && nTop <= rcClip.bottom )
			_DrawRow( hdc, msg, nTop, rcClip );
		nTop += nRowH + _Px( CL_MSG_GAP );
	}

	// the scrollbar indicator, over the rows, inside the clip
	if ( m_nSbarAlpha > 0 && m_nContentH > ( m_rcView.bottom - m_rcView.top ) ) {
		Gdiplus::Graphics g( hdc );
		RECT rcThumb = _ThumbRect();

		g.SetSmoothingMode( Gdiplus::SmoothingModeAntiAlias );
		g.SetPixelOffsetMode( Gdiplus::PixelOffsetModeHalf );
		_FillRoundRect( g, rcThumb, ( rcThumb.right - rcThumb.left ) / 2,
			Gdiplus::Color( (BYTE)m_nSbarAlpha, GetRValue( CLR_SBAR ), GetGValue( CLR_SBAR ), GetBValue( CLR_SBAR ) ) );
	}
	::RestoreDC( hdc, nSaved );
}

BOOL CChatList::OnMouseWheel( int nDelta, const POINT& ptClient ) {
	if ( !::PtInRect( &m_rcView, ptClient ) )
		return FALSE;
	// one notch = three lines, the usual list convention
	int nStep = _Px( CL_WHEEL_STEP );
	m_nScrollTop -= ( nDelta / WHEEL_DELTA ) * nStep;
	_ClampScroll();
	_ShowScrollbar();
	_Invalidate();
	return TRUE;
}
