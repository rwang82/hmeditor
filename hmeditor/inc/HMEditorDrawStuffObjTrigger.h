#ifndef __HMEDITORDRAWSTUFFOBJTRIGGER_H__
#define __HMEDITORDRAWSTUFFOBJTRIGGER_H__
#include "PatternObserver.h"
//
class HMEditorRoot;
//
class HMEditorDrawStuffObjTrigger : public HMObserver {
public:
	HMEditorDrawStuffObjTrigger( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorDrawStuffObjTrigger();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

public:
	BOOL DrawBackwardStuffObj( unsigned int uStuffObjId );
	HMEditorRoot* GetEditorRoot() { return m_pEditorRoot; }

private:
	void _OnHMEDITORDATA_EVENT_INSERT_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_ZOOMSCALE_CHANGE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
private:
	BOOL _DrawBackwardStuffObj( unsigned int uStuffObjId );
	BOOL _EraseBackwardCanvasBk( unsigned int uCLIndex );
	void _DrawWholeLineStuffObj( unsigned int uCLIndex, BOOL bUpdate2View );
	void _EraseWholeLineBk( unsigned int uCLIndex, BOOL bUpdate2View );
	void _DrawAllStuffObjInLayoutEngine( BOOL bUpdate2View );

private:
	HMEditorRoot* m_pEditorRoot;
};



#endif //__HMEDITORDRAWSTUFFOBJTRIGGER_H__