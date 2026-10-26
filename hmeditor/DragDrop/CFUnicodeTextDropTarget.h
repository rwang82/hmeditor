#ifndef __CFUNICODETEXTDROPTARGET_H__
#define __CFUNICODETEXTDROPTARGET_H__
#include "CFDropTargetBase.h"
#include <string>
#include "tchar.h"

class CCFUnicodeTextDropTarget : public CFDropTargetBase{
public:
	CCFUnicodeTextDropTarget();
	virtual ~CCFUnicodeTextDropTarget();
	
	// interface of CFDropTargetBase
public:
	virtual HRESULT Drop( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent);
	virtual HRESULT DragEnter( HMEditorRoot* pEditorRoot, IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect, BOOL* pbEatEvent);
	virtual HRESULT DragOver( HMEditorRoot* pEditorRoot, ULONG grfKeyState, POINTL pMouseInScreen, ULONG *pdwEffect, BOOL* pbEatEvent);
	virtual HRESULT DragLeave( HMEditorRoot* pEditorRoot, BOOL* pbEatEvent );

private:
	void _InsertRawText( HMEditorRoot* pEditorRoot, POINT ptInScreen, const std::basic_string< TCHAR >& tstrRawText );

private:
	unsigned int m_uFlag;
};


#endif //__CFUNICODETEXTDROPTARGET_H__