#ifndef __HMEDITORDROPTARGET_H__
#define __HMEDITORDROPTARGET_H__
#include "HMEditorDefs.h"
#include <deque>
//
class HMEditorRoot;
class CFDropTargetBase;
//
class HMEDITOR_API HMEditorDropTarget {
public:
	typedef std::deque< CFDropTargetBase* > cfdroptarget_container_type;
public:
	HMEditorDropTarget( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorDropTarget();
	
public:
	HRESULT Drop( IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect);
	HRESULT DragEnter(IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect);
	HRESULT DragOver(ULONG grfKeyState, POINTL pMouseInScreen, ULONG *pdwEffect);
	HRESULT DragLeave();
	
public:
	BOOL RegCFDropTarget2Front( CFDropTargetBase* pCFDropTargetObj );
	BOOL RegCFDropTarget2Back( CFDropTargetBase* pCFDropTargetObj );
	
private:
	BOOL _HasCFDropTarget( CFDropTargetBase* pCFDropTargetObj );
	void _DelAllCFDropTargets();

private:
	HMEditorRoot* m_pEditorRoot;
	cfdroptarget_container_type m_containerCFDropTargets;
};

#endif //__HMEDITORDROPTARGET_H__