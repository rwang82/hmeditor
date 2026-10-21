#ifndef __DROPTARGET_H__
#define __DROPTARGET_H__
#include <deque>
//
class HMEditorGateway;
class HMEditorRoot;
//
class CDropTarget : public IDropTarget{
public:
	typedef std::deque< HMEditorGateway* > editorgateway_container_type;
public:
	CDropTarget();
	virtual ~CDropTarget();

	// interface of IUnknown
public:
	ULONG STDMETHODCALLTYPE AddRef();
	ULONG STDMETHODCALLTYPE Release();
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** ppvObject);

	// interface of IDropTarget
public:
	HRESULT STDMETHODCALLTYPE Drop(IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect);
	HRESULT STDMETHODCALLTYPE DragEnter(IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect);
	HRESULT STDMETHODCALLTYPE DragOver(ULONG grfKeyState, POINTL pMouseInScreen, ULONG *pdwEffect);
	HRESULT STDMETHODCALLTYPE DragLeave();

public:
	BOOL RegDropWnd( HWND hWnd );
	BOOL RevokeDropWnd();
	BOOL AddBinding( HMEditorGateway* pEditorGateway );
	BOOL EraseBinding( HMEditorGateway* pEditorGateway );

private:
	BOOL _HasBinding( HMEditorGateway* pEditorGateway );
	void _EraseAllBinding();
	BOOL _HitTest( POINTL pMouseInScreen, HMEditorGateway** ppEditorGatewayHit );

private:
	HWND m_hWndBind;
	__int32 m_nRefCount;
	editorgateway_container_type m_containerGateway;
};

#endif //__DROPTARGET_H__