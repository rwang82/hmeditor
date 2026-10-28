#ifndef __HMEDITORDEFS_H__
#define __HMEDITORDEFS_H__

#ifdef HMEDITOR_EXPORTS
#define HMEDITOR_API __declspec(dllexport)
#else
#define HMEDITOR_API __declspec(dllimport)
#endif

//
#define ZOOMSCALE_MIN (1)
#define ZOOMSCALE_RAW (10)
#define ZOOMSCALE_MAX (40)

// the display cap for picture objects: bigger pictures shrink
// proportionally to fit (never upscale); the raw size stays untouched for
// the JSON round trip. viewing the full-size original is a host feature.
#define STUFFOBJ_PIC_MAX_DISPLAY_WIDTH (240)
#define STUFFOBJ_PIC_MAX_DISPLAY_HEIGHT (240)

//
#define PICOBJTYPE_BMP (1)
#define PICOBJTYPE_GIF (2)
#define PICOBJTYPE_GDIPLUS (3)

//
#define STUFFOBJTYPE_BEGIN (1)
#define STUFFOBJTYPE_UNKNOWN ( STUFFOBJTYPE_BEGIN )
#define STUFFOBJTYPE_TXTSEG ( STUFFOBJTYPE_BEGIN + 1 )
#define STUFFOBJTYPE_PICGDIPLUS ( STUFFOBJTYPE_BEGIN + 2 )
#define STUFFOBJTYPE_PICGIF ( STUFFOBJTYPE_BEGIN + 3 )
#define STUFFOBJTYPE_LINEFEED ( STUFFOBJTYPE_BEGIN + 4 )
#define STUFFOBJTYPE_TAB ( STUFFOBJTYPE_BEGIN + 5 )

//
#define STUFFOBJATTRIBUTETYPE_BEGIN (1)
#define STUFFOBJATTRIBUTETYPE_FONT ( STUFFOBJATTRIBUTETYPE_BEGIN + 1 )
#define STUFFOBJATTRIBUTETYPE_TEXT_COLOR ( STUFFOBJATTRIBUTETYPE_BEGIN + 2 )

//
#define POSOBJTYPE_BASE (0)
#define POSOBJTYPE_TXTSEG (POSOBJTYPE_BASE+1)
#define POSOBJTYPE_STONE (POSOBJTYPE_BASE+2)
#define POSOBJTYPE_BEGIN (POSOBJTYPE_BASE+3)

//
#define COLOR_CANVAS_BK_DEFAULT (RGB(255,255,255))
#define COLOR_CANVAS_TXT_DEFAULT (RGB(0,0,0))

//
#define LINEFEED_SHOW_WIDTH (5)

//
#define CF_NAME_HMEDITOR_DATAEXPORT_JSON (_T("HMEditorDataExportJson"))

//
typedef enum _ENUMFOCUSTYPE { 
	EFOCUSTYPE_WHEEL = 0, 
	EFOCUSTYPE_KEYBOARD,
} ENUMFOCUSTYPE;

//////////////////////////////////////////////////////////////////////////
// define the windows message used by hmeditor.
#define WM_HMEDITOR_BEGIN ( WM_USER + 2026 )
//////////////////////////////////////////////////////////////////////////
// WM_HMEDITOR_DRAWGIFTRIGGER
// wParam - specify the pointer of HMEditorDrawGifEngine. 
// lParam - NONE.
#define WM_HMEDITOR_DRAWGIFTRIGGER ( WM_HMEDITOR_BEGIN + 1 )
//////////////////////////////////////////////////////////////////////////
// WM_HMEDITOR_PHYCARET_BLINK1FRAME
// wParam - specify the pointer of HMPhyCaret
// lParam - NONE.
#define WM_HMEDITOR_PHYCARET_BLINK1FRAME ( WM_HMEDITOR_BEGIN + 2 )
//////////////////////////////////////////////////////////////////////////
// WM_HMEDITOR_PHYCARET_DRAW2ORIGIN
// wParam - specify the pointer of HMPhyCaret
// lParam - NONE.
#define WM_HMEDITOR_PHYCARET_DRAW2ORIGIN ( WM_HMEDITOR_BEGIN + 3 )




#endif //__HMEDITORDEFS_H__