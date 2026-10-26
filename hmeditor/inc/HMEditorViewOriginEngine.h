#ifndef __HMEDITORVIEWORIGINENGINE_H__
#define __HMEDITORVIEWORIGINENGINE_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
//
class HMEditorViewOriginEngine : public HMObserver {
public:
	HMEditorViewOriginEngine( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorViewOriginEngine();

	// interface
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

public:
	void EnterNeutralGear();
	void ExitNeutralGear();
	BOOL IsInNeutralGear();
	
private:
	void _On_HMEDITORCARETENGINE_EVENT_UPDATECARETPOS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORCANVAS_EVENT_CANVASSIZE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORPICKENGINE_EVENT_SETPICKENDPOS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORPICKENGINE_EVENT_PICKENDPOS_MOVE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	BOOL _CalcNewViewLTOriginInCanvas( unsigned int uYPosStartNeedShow, unsigned int uHeightNeedShow, POINT& ptViewLTOriginInCanvasNew );

private:
	HMEditorRoot* m_pEditorRoot;
	unsigned int m_uFlag;
	unsigned int m_uEnterNeutralCount;
};





#endif //__HMEDITORVIEWORIGINENGINE_H__