#include "stdafx.h"
#include "DropTarget.h"
#include "HMEditorGateway.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorDropTarget.h"
#include <assert.h>

CDropTarget::CDropTarget()
: m_hWndBind( NULL )
, m_nRefCount( 0 ){
	CoLockObjectExternal(this, TRUE, 0);
}

CDropTarget::~CDropTarget() {
	_EraseAllBinding();
	CoLockObjectExternal(this, FALSE, 0);
	assert( m_nRefCount == 0 );
}

ULONG STDMETHODCALLTYPE CDropTarget::AddRef() {
	++m_nRefCount;
	if ( m_nRefCount < 0 ) {
		assert( FALSE );
		return 0;
	}
	return m_nRefCount;
}

ULONG STDMETHODCALLTYPE CDropTarget::Release() {
	--m_nRefCount;
	if ( m_nRefCount < 0 ) {
		assert( FALSE );
		return 0;
	}
	return m_nRefCount;
}

HRESULT STDMETHODCALLTYPE CDropTarget::QueryInterface(REFIID iid, void** ppvObject) {
	if(ppvObject == NULL)
		return E_FAIL;

	if (iid == IID_IUnknown)
	{
		AddRef();
		(*ppvObject) = (IUnknown*)this;
		return S_OK;
	}

	if (iid == IID_IDropTarget)
	{
		AddRef();
		(*ppvObject) = (IDropTarget*)this;
		return S_OK;
	}

	return E_FAIL;
}

HRESULT STDMETHODCALLTYPE CDropTarget::Drop(IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect) {
	HMEditorGateway* pEditorGateway = NULL;

	if ( !_HitTest( pMouseInScreen, &pEditorGateway ) ) {
		*pdwEffect = DROPEFFECT_NONE;
		return S_OK;
	}
	if ( !pEditorGateway ) {
		assert( FALSE );
		*pdwEffect = DROPEFFECT_NONE;
		return S_OK;
	}

	return pEditorGateway->GetDropTarget()->Drop( pDataObject, grfKeyState, pMouseInScreen, pdwEffect );
}

HRESULT STDMETHODCALLTYPE CDropTarget::DragEnter(IDataObject* pDataObject, ULONG grfKeyState, POINTL pMouseInScreen, ULONG* pdwEffect) {
	HMEditorGateway* pEditorGateway = NULL;
	editorgateway_container_type::iterator itEditorGateway, iendEditorGateway;

	iendEditorGateway = m_containerGateway.end();
	for ( itEditorGateway = m_containerGateway.begin(); itEditorGateway!=iendEditorGateway; ++itEditorGateway ) {
		pEditorGateway = (*itEditorGateway);
		pEditorGateway->GetDropTarget()->DragEnter( pDataObject, grfKeyState, pMouseInScreen, pdwEffect );
	}

	if ( !_HitTest( pMouseInScreen, &pEditorGateway ) ) {
		*pdwEffect = DROPEFFECT_NONE;
		return S_OK;
	}
	if ( !pEditorGateway ) {
		assert( FALSE );
		*pdwEffect = DROPEFFECT_NONE;
		return S_OK;
	}

	return S_OK;
}

HRESULT STDMETHODCALLTYPE CDropTarget::DragOver(ULONG grfKeyState, POINTL pMouseInScreen, ULONG *pdwEffect) {
	HMEditorGateway* pEditorGateway = NULL;

	if ( !_HitTest( pMouseInScreen, &pEditorGateway ) ) {
		*pdwEffect = DROPEFFECT_NONE;
		return S_OK;
	}
	if ( !pEditorGateway ) {
		assert( FALSE );
		*pdwEffect = DROPEFFECT_NONE;
		return S_OK;
	}
	
	return pEditorGateway->GetDropTarget()->DragOver( grfKeyState, pMouseInScreen, pdwEffect );
}

HRESULT STDMETHODCALLTYPE CDropTarget::DragLeave() {
	return S_OK;
}

BOOL CDropTarget::RegDropWnd( HWND hWnd ) {
	if ( m_hWndBind ) {
		assert( FALSE );
		return FALSE;
	}
	if ( !::IsWindow( hWnd ) ) {
		assert( FALSE );
		return FALSE;
	}
	HRESULT hRes;

	hRes = ::RegisterDragDrop( hWnd, this );
	if ( hRes == S_OK ) {
		m_hWndBind = hWnd;
		return TRUE;
	}
	
	return FALSE;
}

BOOL CDropTarget::RevokeDropWnd() {
	if ( !m_hWndBind ) {
		return TRUE;
	}
	if ( !::IsWindow( m_hWndBind ) ) {
		assert( FALSE );
		return FALSE;
	}
	HRESULT hRes;

	hRes = ::RevokeDragDrop( m_hWndBind );
	if ( hRes == S_OK ) {
		m_hWndBind = NULL;
		return TRUE;
	}
	return FALSE;
}

BOOL CDropTarget::AddBinding( HMEditorGateway* pEditorGateway ) {
	if ( _HasBinding( pEditorGateway ) ) {
		assert( FALSE );
		return FALSE;
	}
	
	m_containerGateway.push_back( pEditorGateway );
	return TRUE;
}

void CDropTarget::_EraseAllBinding() {
	m_containerGateway.clear();
}

BOOL CDropTarget::EraseBinding( HMEditorGateway* pEditorGateway ) {
	if ( !_HasBinding( pEditorGateway ) ) {
		assert( FALSE );
		return FALSE;
	}
	editorgateway_container_type::iterator itEditorGateway, iendEditorGateway;

	iendEditorGateway = m_containerGateway.end();
	for ( itEditorGateway = m_containerGateway.begin(); itEditorGateway!=iendEditorGateway; ++itEditorGateway ) {
		if ( (*itEditorGateway) == pEditorGateway ) {
			m_containerGateway.erase( itEditorGateway );
			return TRUE;
		}
	}

	return FALSE;
	
}  

BOOL CDropTarget::_HasBinding( HMEditorGateway* pEditorGateway ) {
	if ( !pEditorGateway )
		return FALSE;
	editorgateway_container_type::iterator itEditorGateway, iendEditorGateway;
	
	iendEditorGateway = m_containerGateway.end();
	for ( itEditorGateway = m_containerGateway.begin(); itEditorGateway!=iendEditorGateway; ++itEditorGateway ) {
		if ( (*itEditorGateway) == pEditorGateway ) 
			return TRUE;
	}
	
	return FALSE;
}

BOOL CDropTarget::_HitTest( POINTL pMouseInScreen, HMEditorGateway** ppEditorGatewayHit ) {
	if ( !m_hWndBind || !ppEditorGatewayHit ) {
		assert( FALSE );
		return FALSE;
	}
	editorgateway_container_type::iterator itEditorGateway, iendEditorGateway;
	HMEditorRoot* pEditorRoot = NULL;
	POINT ptInClient;	
	RECT rcViewInClient;

	ptInClient.x = pMouseInScreen.x;
	ptInClient.y = pMouseInScreen.y;
	if ( !::ScreenToClient( m_hWndBind, &ptInClient ) ) {
		assert( FALSE );
		return FALSE;
	}
	iendEditorGateway = m_containerGateway.end();
	for ( itEditorGateway = m_containerGateway.begin(); itEditorGateway!=iendEditorGateway; ++itEditorGateway ) {
		pEditorRoot = (*itEditorGateway)->GetEditorRoot();
		pEditorRoot->m_pEditorView->GetRect( rcViewInClient );
		{
			if ( ptInClient.x > 100 ) {
			}
		}
		if ( ::PtInRect( &rcViewInClient, ptInClient ) ) {
			//{
			//	TCHAR szMsg[400];
			//	_stprintf_s( szMsg, _T("HitTest Success! ptInClient.x:%d, ptInClient.y:%d, m_containerGateway.size():%d\n HMEditor l:%d, r:%d, t:%d, b:%d"), ptInClient.x, ptInClient.y, m_containerGateway.size(), rcViewInClient.left, rcViewInClient.right, rcViewInClient.top, rcViewInClient.bottom );
			//	::MessageBox( NULL, szMsg, _T("in _HitTest"), MB_OK );
			//}
			*ppEditorGatewayHit = (*itEditorGateway);
			return TRUE; // HitTest.
		}
	}

	return FALSE;
}