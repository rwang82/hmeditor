#ifndef __HMEDITORPICKENGINE_H__
#define __HMEDITORPICKENGINE_H__
#include "PatternObserver.h" 
#include <map>
#include <deque>
//
class HMEditorRoot;
struct HMEditorWndMsg;
class PosObjBase;
class PickEngineStateBase;
class HMEditorPickEngine;
class StuffObjBase;
//
class PickEngineStateBase {
public:
	PickEngineStateBase( HMEditorPickEngine* pEditorPickEngine );
	virtual ~PickEngineStateBase();

public:
	virtual void On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) = 0;
	virtual void ReSet() = 0;

protected:
	HMEditorPickEngine* m_pEditorPickEngine;
};
//
class HMEditorPickEngine : public HMObserver, public HMSubject {
	friend class CPickEngineStateInit;
	friend class CPickEngineStatePickSuccess;
	friend class CPickEngineStateMoveStuffObj;
	friend class CCmdDeletePickedObjs;
	friend class CCmdSetAttribute;
public:
	enum ENUMPICKSTATETYPE { 
		EPICKSTATE_INIT = 0,
		EPICKSTATE_PICK_SUCCESS,
		EPICKSTATE_MOVE_STUFFOBJ,
	};
	typedef std::map< int, PickEngineStateBase* > state2pickengine_map_type;
	typedef std::deque< unsigned int > stuffobjid_container_type;
	
public:
	HMEditorPickEngine( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorPickEngine();
	
	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
public:
	ENUMPICKSTATETYPE GetPickState() const { return m_ePickState; } 
	BOOL GetPickRange( const PosObjBase** ppPosObjForward, const PosObjBase** ppPosObjBackward );
	BOOL SetPickRange( const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward );
	void CancelPick();
	BOOL IsInMousePickMode();
	BOOL IsInDragDropMode();
	void PickAll();
	BOOL IsPointInPickDestrict( const POINT& ptHitTestInCanvas );
	
private:
	void _On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORCARETENGINE_EVENT_CARETOBJ_MOVE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORDATA_EVENT_INSERT_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
private:
	void _MovePickEndPos_Left();
	void _MovePickEndPos_Right();
	void _MovePickEndPos_Up();
	void _MovePickEndPos_Down();
	void _MovePickEndPos_Home();
	void _MovePickEndPos_End();

private:
	void _SetPickStartPosObj( PosObjBase* pPosObj );
	void _SetPickEndPosObj( PosObjBase* pPosObj, const unsigned int* puXPosInCanvasOrigin = NULL );
	void _Init();
	void _UnInit();
	PickEngineStateBase* _GetEngineInner();
	void _SetPickState( ENUMPICKSTATETYPE ePickState );
	BOOL _CreatePosObj( unsigned int uCanvasLineIndex, unsigned int uXPosInCanvas, PosObjBase** ppPosObjHit );
	void _CheckPickEngineState();
	BOOL _GetPickRange( const PosObjBase** ppPosObjForward, const PosObjBase** ppPosObjBackward );
	BOOL _FetchStuffObjId( const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, stuffobjid_container_type& containerStuffObjIdSel );
	void _DrawStuffObjState();
	void _FilterStuffObjId( const stuffobjid_container_type& containerStuffObjIdSelOld, const stuffobjid_container_type& containerStuffObjIdSelCur, 
		stuffobjid_container_type& containerStuffObjIdResumeToNormal );
	void _UnionStuffObjIdContainer( const stuffobjid_container_type& containerSrc1, const stuffobjid_container_type& containerSrc2, stuffobjid_container_type& containerDest );
	BOOL _IsPointInPickDestrict( const POINT& ptHitTestInCanvas );
	void _SetLBtnDownMoveBeginPoint( const POINT& ptMoveBegin );
	void _ClearLBtnDownMoveBeginPoint();
	void _EnableMousePick( BOOL bEnable );
	BOOL _IsMousePickEnable();
	BOOL _MakeSurePickStartEndPos();
	void _EnterDragDropMode();
	void _ExitDragDropMode();
	
private:
	ENUMPICKSTATETYPE m_ePickState;
	HMEditorRoot* m_pEditorRoot;
	PosObjBase* m_pPosObjPickStart;
	PosObjBase* m_pPosObjPickEnd;
	state2pickengine_map_type m_mapState2Engine;
	stuffobjid_container_type m_containerStuffObjIdSel;
	POINT* m_ptLBtnDownMoveBegin;
	unsigned int m_uFlag;
	unsigned int m_uPickEndXPosOrigin;
};



#endif //__HMEDITORPICKENGINE_H__