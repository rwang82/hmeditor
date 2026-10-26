#ifndef __HMEDITORCANVAS_H__
#define __HMEDITORCANVAS_H__
#include <deque>
#include "PatternObserver.h"
#include "Gdiplus.h"
#include "HMEditorDefs.h"
//
class StuffObjBase;
class HMEditorData;
class HMEditorView;
//
class HMEDITOR_API HMEditorCanvas : public HMSubject {
	friend class HMEditorLayoutEngine;
	friend class HMEditorDrawStuffObjTrigger;
	// type define
public:
	typedef std::deque< RECT* > rect_container_type;

public:
	HMEditorCanvas( HMEditorView* pEditorView );
	virtual ~HMEditorCanvas();

public:
	void UpdateCanvas2View();
	void UpdateCanvas2View( HDC hDC );
	void UpdateRect2View( HDC hDC, const RECT& rectInWnd );
	SIZE GetSize() { return m_sizeCanvas; }
	BOOL PointCanvas2Client( const POINT& ptInCanvas, POINT& ptInClient );
	BOOL PointClient2Canvas( const POINT& ptInClient, POINT& ptInCanvas );
	POINT GetViewLTOriginInCanvas() { return m_ptViewLTOriginInCanvas; };
	BOOL SetViewLTOriginInCanvas( POINT ptInCanvas );
	// grow the canvas to at least the given size, without relayout/redraw.
	// keeps the invariant "canvas >= view" when the view geometry is updated
	// before an (expensive, maybe deferred) relayout.
	void GrowToCover( unsigned int uWidthNeed, unsigned int uHeightNeed );
	BOOL RectCanvas2Wnd( const RECT& rectInCanvas, RECT& rectInWnd );
	BOOL RectWnd2Canvas( const RECT& rectInWnd, RECT& rectInCanvas );
	void AddStopUpdate2ViewRefCount();
	void ReleaseStopUpdate2ViewRefCount();

	// draw method.
public:
	BOOL SetFont( unsigned int uFontId );
	unsigned int GetCurFontId() { return m_uCurFontId; }
	BOOL DrawText( LPCTSTR lpString, int nCount, LPRECT lpRect, UINT uFormat, BOOL bUpdate2View = FALSE );
	BOOL FillRect( const RECT& rect, COLORREF clr, BOOL bUpdate2View = FALSE );
	BOOL DrawRectFrame( const RECT& rect, COLORREF clr, BOOL bUpdate2View = FALSE );
	BOOL BitBlt( const RECT& rcInCanvas, HBITMAP hBitmap, BOOL bUpdate2View = FALSE );
	BOOL StretchBlt( const RECT& rcInCanvas, HBITMAP hBitmap, const SIZE& sizeBitmapRaw, BOOL bUpdate2View = FALSE );
	BOOL BitBlt( const RECT& rcInCanvas, HDC hDCSrc, int nXSrc, int nYSrc, BOOL bUpdate2View = FALSE );
	BOOL StretchBlt( const RECT& rcInCanvas, HDC hDCSrc, int nXSrc, int nYSrc, int nWidthSrc, int nHeightSrc, BOOL bUpdate2View = FALSE );
	BOOL InvertRect( const RECT& rcInCanvas, BOOL bUpdate2View = FALSE );
	COLORREF SetTextColor( COLORREF clrText );
	COLORREF GetTextColor() { return m_clrTxt; }
	COLORREF SetBkColor( COLORREF clrBk );
	COLORREF GetBkColor() { return m_clrBK; };
	BOOL DrawImage( Gdiplus::Image* pImage, RECT& rcInCanvas, BOOL bUpdate2View = FALSE );
	
	// helper
protected:
	BOOL _UpdateMemBitmap( const SIZE& newMemBitmapSize );
	BOOL _UpdateRect2View( const RECT& rectInCanvas );
	BOOL _UpdateRect2View( HDC hDC, const RECT& rectInCanvas );
	BOOL _UpdateCanvas2View( HDC hDC );
	BOOL _IsInViewArea( const RECT& rectInCanvas );
	BOOL _IsEqualSize( const RECT& lhRect, const RECT& rhRect );
	BOOL _RectCanvas2Wnd( const RECT& rectInCanvas, RECT& rectInWnd );
	BOOL _RectWnd2Canvas( const RECT& rectInWnd, RECT& rectInCanvas );
	BOOL _PointCanvas2Client( const POINT& ptInCanvas, POINT& ptInClient );
	BOOL _PointClient2Canvas( const POINT& ptInClient, POINT& ptInCanvas );
	BOOL _GetRectViewInCanvas( RECT& rectViewInCanvas );
	BOOL _GetAllDirtyAreaUnionRect( RECT& rectUnionDirty ) const;
	void _ClearAllDirtyArea();
	void _UpdateDirtyAreaRecords( const RECT& rcInCanvasUpdated );
	BOOL _IntersectViewArea( LPRECT lprcDst, const RECT *lprcSrc );
	void _AddDirtyArea( const RECT& rectDirtyArea );
	void _EraseCanvasBK();
	void _EraseCanvasBK( const RECT& rectInCanvas );
	void _SetCanvasSize( const SIZE& newCanvasSize );
	BOOL _SetFont( unsigned int uFontId );
	void _Notify( event_id_type idEvent, LPARAM pEventParam, LPARAM pEventParam2 );
	void _InitFont( unsigned int uFontId );
	void _UnInitFont();

protected:
	HMEditorView* m_pEditorView;
	SIZE m_sizeCanvas;
	SIZE m_sizeMemBitmap;
	POINT m_ptViewLTOriginInCanvas;
	HDC m_hCanvasDC;
	HBITMAP m_hCanvasBitmap;
	HBITMAP m_hCanvasBitmapOld;
	rect_container_type m_containerDirtyArea;
	COLORREF m_clrBK;
	COLORREF m_clrTxt;
	unsigned int m_uCurFontId;
	HFONT m_hFontOrigin;
	unsigned int m_uFlag;
	unsigned int m_uStopUpdate2ViewRefCount;
};



#endif //__HMEDITORCANVAS_H__