#ifndef __HMEDITOREVENTDEFS_H__
#define __HMEDITOREVENTDEFS_H__

//////////////////////////////////////////////////////////////////////////
#define HMEDITOR_EVENT_BEGIN (10000)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORDATA_EVENT_PUSHBACK_STUFFOBJ
// pEventParam - StuffObjBase*
// pEventParam2 - NONE.
//#define HMEDITORDATA_EVENT_PUSHBACK_STUFFOBJ (HMEDITOR_EVENT_BEGIN+1)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORVIEW_EVENT_SIZE
// pEventParam - SIZE* newSizeView
// pEventParam2 - HMEditorData* 
#define HMEDITORVIEW_EVENT_SIZE (HMEDITOR_EVENT_BEGIN+2)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORVIEW_EVENT_WIDTH
// pEventParam - SIZE* sizeCanvasOld.
// pEventParam2 - unsigned int uWidthCanvasNew
#define HMEDITORCANVAS_EVENT_WIDTH (HMEDITOR_EVENT_BEGIN+3)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORDATA_EVENT_DELETING_STUFFOBJ
// pEventParam - StuffObjBase* specify the stuff object been deleting.
// pEventParam2 - NONE.
//#define HMEDITORDATA_EVENT_DELETING_STUFFOBJ (HMEDITOR_EVENT_BEGIN+4)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORCANVAS_EVENT_HEIGHTONLY
// pEventParam - NONE.
// pEventParam2 - NONE.
#define HMEDITORCANVAS_EVENT_HEIGHTONLY (HMEDITOR_EVENT_BEGIN+5)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORVIEW_EVENT_ATTACHWINDOW
// pEventParam - specify the HWND handle of new window.
// pEventParam2 - specify the HWND handle of old window.
#define HMEDITORVIEW_EVENT_ATTACHWINDOW (HMEDITOR_EVENT_BEGIN+6)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORVIEW_EVENT_MOVE
// pEventParam - specify the pointer of new view rect 
// pEventParam2 - specify the pointer of old view rect.
#define HMEDITORVIEW_EVENT_MOVE (HMEDITOR_EVENT_BEGIN+7)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORWNDMSGSINK_EVENT_MSG
// pEventParam - specify the pointer of HMEditorWndMsg
// pEventParam2 - NONE.
#define HMEDITORWNDMSGSINK_EVENT_MSG (HMEDITOR_EVENT_BEGIN+8)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORLAYOUTENGINE_EVENT_CALCALLSTUFFOBJPOSITION
// pEventParam - NONE.
// pEventParam2 - NONE.
#define HMEDITORLAYOUTENGINE_EVENT_CALCALLSTUFFOBJPOSITION (HMEDITOR_EVENT_BEGIN+9)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORCANVAS_EVENT_CANVASSIZE
// pEventParam - NONE.
// pEventParam2 - NONE.
#define HMEDITORCANVAS_EVENT_CANVASSIZE (HMEDITOR_EVENT_BEGIN+10)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORDATA_EVENT_INSERT_STUFFOBJ
// pEventParam - StuffObjBase*
// pEventParam2 - specify the index of new stuffobj in HMEditorData's stuffobj queue.
#define HMEDITORDATA_EVENT_INSERT_STUFFOBJ (HMEDITOR_EVENT_BEGIN+11)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORDATA_EVENT_ERASING_STUFFOBJ
// pEventParam - StuffObjBase*
// pEventParam2 - specify the index of stuffobj in HMEditorData's stuffobj queue have been erased.
#define HMEDITORDATA_EVENT_ERASING_STUFFOBJ (HMEDITOR_EVENT_BEGIN+12)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORPICKENGINE_EVENT_STATE_CHANGED 
// pEventParam - specify the old state
// pEventParam2 - specify the new state
#define HMEDITORPICKENGINE_EVENT_STATE_CHANGED (HMEDITOR_EVENT_BEGIN+13)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_BEGIN
// pEventParam - specify m_hCanvasDC.
// pEventParam2 - specify the pointer of rect in canvas need update.
#define HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_BEGIN (HMEDITOR_EVENT_BEGIN+14)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_END
// pEventParam - 
// pEventParam2 - 
#define HMEDITORCANVAS_EVENT_UPDATERECT2VIEW_END (HMEDITOR_EVENT_BEGIN+15)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING
// pEventParam - specify the old caret object.
// pEventParam2 - specify the new caret object.
#define HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING (HMEDITOR_EVENT_BEGIN+16)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS
// pEventParam -
// pEventParam2 -
#define HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS (HMEDITOR_EVENT_BEGIN+17)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORCARETENGINE_EVENT_UPDATECARETPOS
// pEventParam - specify the current caret object.
// pEventParam2 - 0.
#define HMEDITORCARETENGINE_EVENT_UPDATECARETPOS (HMEDITOR_EVENT_BEGIN+18)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORPICKENGINE_EVENT_SETPICKENDPOS
// pEventParam - specify the new pick end position.
// pEventParam2 - 0.
#define HMEDITORPICKENGINE_EVENT_SETPICKENDPOS (HMEDITOR_EVENT_BEGIN+19)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORPICKENGINE_EVENT_PICKENDPOS_MOVE
// pEventParam - specify the pick end position.
// pEventParam2 - 0.
#define HMEDITORPICKENGINE_EVENT_PICKENDPOS_MOVE (HMEDITOR_EVENT_BEGIN+20)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORCARETENGINE_EVENT_CARETOBJ_MOVE
// pEventParam - specify the pointer of current caret object, after move.
// pEventParam2 - 0.
#define HMEDITORCARETENGINE_EVENT_CARETOBJ_MOVE (HMEDITOR_EVENT_BEGIN+21)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORDATA_EVENT_ERASING_STUFFOBJS
// pEventParam - specify the pointer of stuffobjid_container_type.
// pEventParam2 - 0.
#define HMEDITORDATA_EVENT_ERASING_STUFFOBJS (HMEDITOR_EVENT_BEGIN+22)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORDATA_EVENT_INSERT_STUFFOBJS
// pEventParam - specify the pointer of stuffobj_container_type
// pEventParam2 - specify the insert point index.
#define HMEDITORDATA_EVENT_INSERT_STUFFOBJS (HMEDITOR_EVENT_BEGIN+23)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORDATA_EVENT_ZOOMSCALE_CHANGE
// pEventParam - specify the new zoom scale.
// pEventParam - specify the old zoom scale.
#define HMEDITORDATA_EVENT_ZOOMSCALE_CHANGE (HMEDITOR_EVENT_BEGIN+24)
//////////////////////////////////////////////////////////////////////////
// event - HMEDITORCFGPARAM_EVENT_READONLY_CHANGE (subject: HMEditorCfgParam)
// pEventParam - specify the new read-only state (TRUE / FALSE).
// pEventParam2 - specify the old read-only state.
#define HMEDITORCFGPARAM_EVENT_READONLY_CHANGE (HMEDITOR_EVENT_BEGIN+25)

#endif //__HMEDITOREVENTDEFS_H__