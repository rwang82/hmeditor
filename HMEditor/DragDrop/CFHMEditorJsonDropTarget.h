#ifndef __CFHMEDITORJSONDROPTARGET_H__
#define __CFHMEDITORJSONDROPTARGET_H__
#include "CFDropTargetBase.h"

class CCFHMEditorJsonDropTarget : public CFDropTargetBase{
public:
	CCFHMEditorJsonDropTarget();
	virtual ~CCFHMEditorJsonDropTarget();

	// interface of CFDropTargetBase
public:
	virtual HRESULT Drop( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent);
	virtual HRESULT DragEnter( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent);
	virtual HRESULT DragOver( HMEditorRoot* pEditorRoot, ULONG grfKeyState, POINTL pMouseInScreen, ULONG *pdwEffect, BOOL* pbEatEvent);
	virtual HRESULT DragLeave( HMEditorRoot* pEditorRoot, BOOL* pbEatEvent );
	
private:
	void _InsertHMEditorJsonData( HMEditorRoot* pEditorRoot, POINT ptInScreen, const char* szHMEditorJsonData );

private:
	unsigned int m_uFlag;
	unsigned int m_uFmtDataExportJson;
};



#endif //__CFHMEDITORJSONDROPTARGET_H__