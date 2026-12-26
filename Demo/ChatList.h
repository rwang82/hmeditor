#ifndef __CHATLIST_H__
#define __CHATLIST_H__

#include "stdafx.h"
#include <string>
#include <vector>
#include <gdiplus.h>

// CChatList: the demo's own chat output list.
//
// The message display area is the HOST's job - the DLL scope is the input box
// (see README), so the demo deliberately does NOT put a second engine there.
// This is a small hand-written control instead (~450 lines): a round avatar
// with the sender's initial, name + time above the bubble, an 80%-capped
// word-wrapped bubble (peer left / self right), a centred grey system row,
// and wheel scrolling that sticks to the bottom and never disturbs a reader
// who scrolled up.
class CChatList {
public:
	enum ESender { SENDER_PEER = 0, SENDER_SELF = 1, SENDER_SYSTEM = 2 };

	// the scrollbar indicator's fade timer runs on the host window; the host
	// forwards WM_TIMER with this id to OnTimer()
	static const UINT_PTR TIMERID_SBAR = 1003;

	struct CMessage {
		ESender eSender;
		std::basic_string< TCHAR > strName;
		std::basic_string< TCHAR > strTime;
		std::basic_string< TCHAR > strText;
		Gdiplus::Image* pImage;      // owned; NULL for a text row
		int nImgW, nImgH;            // display size after the clamp
		int nRowH;                   // measured at the current width
		CMessage()
		: eSender( SENDER_PEER ), pImage( NULL ), nImgW( 0 ), nImgH( 0 ), nRowH( 0 ) {}
		~CMessage() { delete pImage; }
	private:
		CMessage( const CMessage& );
		CMessage& operator=( const CMessage& );
	};
	typedef std::vector< CMessage* > msg_container_type;

public:
	CChatList();
	~CChatList();

	void Attach( HWND hWnd );
	void SetDpi( int nDpi );
	void Move( int x, int y, int nW, int nH );
	RECT GetRect() const { return m_rcView; }
	void Clear();

	void AppendText( ESender eSender, const TCHAR* szName, const TCHAR* szTime, const TCHAR* szText );
	void AppendImage( ESender eSender, const TCHAR* szName, const TCHAR* szTime, const TCHAR* szPath );
	void ScrollToBottom();

	void OnPaint( HDC hdc, const RECT& rcPaint );
	BOOL OnMouseWheel( int nDelta, const POINT& ptClient );

	// scrollbar indicator: a thin thumb at the right edge while the content
	// overflows. It shows on scroll, on hovering the strip and while dragging,
	// then fades out after a short idle. The thumb takes the click: the host
	// SetCapture()s on TRUE and routes WM_MOUSEMOVE / WM_LBUTTONUP back.
	BOOL OnLButtonDown( const POINT& ptClient );
	void OnMouseMove( const POINT& ptClient );
	void OnLButtonUp();
	void OnTimer();
	BOOL IsDragging() const { return m_bSbarDrag; }

	unsigned int GetCount() const { return (unsigned int)m_containerMsgs.size(); }
	BOOL IsAtBottom() const { return m_bStick; }

	// palette: kept public so the host can match the input card to it
	static COLORREF BkColor() { return RGB( 247, 248, 249 ); }
	static COLORREF PeerBubbleColor() { return RGB( 255, 255, 255 ); }
	static COLORREF SelfBubbleColor() { return RGB( 149, 236, 105 ); }

private:
	void _MeasureAll();
	int  _MeasureRow( CMessage* pMsg );
	// rcClip: the view rect in client coords. GDI+ takes over the DC's clip
	// region as soon as a Graphics is constructed, so every row re-applies it
	// ( Graphics::SetClip for the GDI+ calls, IntersectClipRect for DrawText )
	// - without that a half-scrolled row bleeds into the toolbar above.
	void _DrawRow( HDC hdc, const CMessage& msg, int nTop, const RECT& rcClip );
	int  _Px( int n ) const { return ::MulDiv( n, m_nDpi, 96 ); }
	int  _MaxScroll() const;
	void _ClampScroll();
	void _Invalidate();
	RECT _StripRect() const;
	RECT _ThumbRect() const;
	void _ShowScrollbar();
	void _InvalidateStrip();
	void _CreateFonts();
	void _DestroyFonts();

private:
	HWND m_hWnd;
	RECT m_rcView;
	int m_nDpi;
	msg_container_type m_containerMsgs;
	int m_nContentH;
	int m_nScrollTop;
	BOOL m_bStick;              // the reader is at the bottom
	HFONT m_hFontText;
	HFONT m_hFontName;
	int m_nSbarAlpha;           // 0 = hidden, 255 = fully shown, fades between
	DWORD m_dwSbarLast;         // GetTickCount() of the last scroll / hover
	BOOL m_bSbarDrag;
	int m_nSbarDragOff;         // cursor y inside the thumb at drag start
};

#endif // __CHATLIST_H__
