#ifndef __CFDROPTARGETBASE_H__
#define __CFDROPTARGETBASE_H__
#include "HMEditorDefs.h"
//
class HMEditorRoot;
//
class HMEDITOR_API CFDropTargetBase {
public:
	CFDropTargetBase(){};
	virtual ~CFDropTargetBase(){};

public:
	virtual HRESULT Drop( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent) = 0;
	virtual HRESULT DragEnter( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent) = 0;
	virtual HRESULT DragOver( HMEditorRoot* pEditorRoot, ULONG grfKeyState, POINTL pMouseInScreen, ULONG *pdwEffect, BOOL* pbEatEvent) = 0;
	virtual HRESULT DragLeave( HMEditorRoot* pEditorRoot, BOOL* pbEatEvent ) = 0;

};


#endif //__CFDROPTARGETBASE_H__