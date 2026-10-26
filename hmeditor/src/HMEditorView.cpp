#include "stdafx.h"
#include "HMEditorView.h"
#include "StuffObjBase.h"
#include "HMEditorData.h"
#include "HMEditorEventDefs.h"
#include <assert.h>
#include <map>

// SetTimer with a NULL hwnd ignores the caller-supplied id and hands back a system-generated
// one, so the callback can only recover the view instance through a registry.
// touched on the UI thread only.
static std::map< UINT_PTR, HMEditorView* > s_mapWidthMoveTimerId2View;

HMEditorView::HMEditorView()
: m_hWndAttached( NULL )
, m_pEditorCanvas( NULL )
, m_bWidthMovePending( FALSE )
, m_bWidthMovePendingRepaint( FALSE )
, m_uWidthMoveTimerId( 0 ) {
	memset( &m_rectViewInWnd, 0, sizeof(RECT) );
	memset( &m_rcWidthMovePendingOld, 0, sizeof(RECT) );
	m_pEditorCanvas = new HMEditorCanvas( this );
}

HMEditorView::~HMEditorView() {
	if ( m_uWidthMoveTimerId ) {
		s_mapWidthMoveTimerId2View.erase( m_uWidthMoveTimerId );
		::KillTimer( NULL, m_uWidthMoveTimerId );
		m_uWidthMoveTimerId = 0;
	}
	m_bWidthMovePending = FALSE;
	if ( m_pEditorCanvas ) {
		delete m_pEditorCanvas;
		m_pEditorCanvas = NULL;
	}
}

void HMEditorView::Move( HMEditorData* pEditorData, int X, int Y, unsigned int uWidth, unsigned int uHeight, BOOL bRepaint ) {
	if ( !m_pEditorCanvas ) return;
	RECT rcViewInWndNew;
	::SetRect( &rcViewInWndNew, X, Y, X + uWidth, Y + uHeight );
	if ( memcmp( &m_rectViewInWnd, &rcViewInWndNew, sizeof(RECT) ) == 0 )
		return;
	RECT rcViewInWndOld;

	rcViewInWndOld = m_rectViewInWnd;
	m_rectViewInWnd = rcViewInWndNew;

	BOOL bWidthChanged = ( ( rcViewInWndNew.right - rcViewInWndNew.left )
		!= ( rcViewInWndOld.right - rcViewInWndOld.left ) );
	if ( bWidthChanged ) {
		// width change triggers full relayout & full redraw in observers (expensive).
		// during interactive resize WM_SIZE storms in per pixel step, so coalesce rapid
		// moves: update geometry now, but notify observers once with the final rect
		// after a short debounce.
		if ( !m_bWidthMovePending ) {
			m_rcWidthMovePendingOld = rcViewInWndOld;
			m_bWidthMovePending = TRUE;
		}
		m_bWidthMovePendingRepaint = bRepaint; // the latest intent wins
		// keep the invariant "canvas >= view" while the relayout is deferred:
		// grow the canvas cheaply (bitmap only, no relayout/erase/redraw),
		// otherwise view-origin clamping (ViewOriginEngine) trips its assert.
		m_pEditorCanvas->GrowToCover(
			(unsigned int)( rcViewInWndNew.right - rcViewInWndNew.left ),
			(unsigned int)( rcViewInWndNew.bottom - rcViewInWndNew.top ) );
		if ( m_uWidthMoveTimerId ) {
			s_mapWidthMoveTimerId2View.erase( m_uWidthMoveTimerId );
			::KillTimer( NULL, m_uWidthMoveTimerId );
			m_uWidthMoveTimerId = 0;
		}
		UINT_PTR uTimerIdNew = ::SetTimer( NULL, 0, WIDTHMOVE_DEBOUNCE_MS, _WidthMoveTimerProc );
		if ( uTimerIdNew ) {
			m_uWidthMoveTimerId = uTimerIdNew;
			s_mapWidthMoveTimerId2View[ uTimerIdNew ] = this;
		} else {
			// no timer available: flush synchronously (fall back to the old behavior),
			// otherwise the pending layout would never settle.
			_FlushPendingWidthMove();
		}
		return;
	}

	if ( !bRepaint ) {
		m_pEditorCanvas->AddStopUpdate2ViewRefCount();
	}

	Notify( HMEDITORVIEW_EVENT_MOVE, (LPARAM)&rcViewInWndNew, (LPARAM)&rcViewInWndOld );

	if ( !bRepaint ) {
		m_pEditorCanvas->ReleaseStopUpdate2ViewRefCount();
	}
}

void HMEditorView::FlushPendingLayout() {
	if ( m_uWidthMoveTimerId ) {
		s_mapWidthMoveTimerId2View.erase( m_uWidthMoveTimerId );
		::KillTimer( NULL, m_uWidthMoveTimerId );
		m_uWidthMoveTimerId = 0;
	}
	_FlushPendingWidthMove();
}

VOID CALLBACK HMEditorView::_WidthMoveTimerProc( HWND hWnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime ) {
	std::map< UINT_PTR, HMEditorView* >::iterator itMap;

	itMap = s_mapWidthMoveTimerId2View.find( idEvent );
	if ( itMap == s_mapWidthMoveTimerId2View.end() )
		return;
	HMEditorView* pThis = itMap->second;
	s_mapWidthMoveTimerId2View.erase( itMap );
	// single flush path: FlushPendingLayout kills the timer (m_uWidthMoveTimerId
	// equals idEvent here - both are touched on the UI thread only) and settles.
	pThis->FlushPendingLayout();
}

void HMEditorView::_FlushPendingWidthMove() {
	if ( !m_bWidthMovePending )
		return;
	RECT rcViewInWndNew;
	RECT rcViewInWndOld;

	m_bWidthMovePending = FALSE;
	rcViewInWndNew = m_rectViewInWnd;         // the final rect
	rcViewInWndOld = m_rcWidthMovePendingOld; // the rect before this resize sequence

	if ( !m_bWidthMovePendingRepaint ) {
		m_pEditorCanvas->AddStopUpdate2ViewRefCount();
	}

	Notify( HMEDITORVIEW_EVENT_MOVE, (LPARAM)&rcViewInWndNew, (LPARAM)&rcViewInWndOld );

	if ( !m_bWidthMovePendingRepaint ) {
		m_pEditorCanvas->ReleaseStopUpdate2ViewRefCount();
	}
}

void HMEditorView::GetRect( RECT& rectView ) {
	rectView = m_rectViewInWnd;
}

void HMEditorView::AttachWindow( HWND hWndAttached ) {
	HWND hWndOld;

	hWndOld = m_hWndAttached;
	m_hWndAttached = hWndAttached;
	Notify( HMEDITORVIEW_EVENT_ATTACHWINDOW, (LPARAM)hWndAttached, (LPARAM)hWndOld );
}

void HMEditorView::UpdateRect2DC( HDC hDC, const RECT& rectInWnd ) {
	if ( !m_pEditorCanvas ) return;
	RECT rectNeedUpdate;

	if ( ::IntersectRect( &rectNeedUpdate, &rectInWnd, &m_rectViewInWnd ) ) {
		m_pEditorCanvas->UpdateRect2View( hDC, rectNeedUpdate );
	}
}