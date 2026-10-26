#include "stdafx.h"
#include "HMEditorDropSource.h"
#include <assert.h>

HMEditorDropSource::HMEditorDropSource()
: m_uRefCount( 0 )
, m_bDropped( 1 ) {

}

HMEditorDropSource::~HMEditorDropSource() {
	assert( m_uRefCount == 0 );
}

HRESULT STDMETHODCALLTYPE HMEditorDropSource::QueryInterface( 
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ __RPC__deref_out void __RPC_FAR *__RPC_FAR *ppvObject) {

		*ppvObject=NULL;
		if( IsEqualIID( riid, IID_IUnknown ) )
			*ppvObject = (IUnknown*)this;
		else if( IsEqualIID( riid, IID_IDispatch ) )
			*ppvObject = (IDispatch*)this;
		else if( IsEqualIID( riid, IID_IDropSource ) )
			*ppvObject = (IDropSource*)this;
		else
			return E_NOINTERFACE;
		AddRef();
		return S_OK;
}

ULONG STDMETHODCALLTYPE HMEditorDropSource::AddRef( void) {
	
	return ++m_uRefCount;
}

ULONG STDMETHODCALLTYPE HMEditorDropSource::Release( void) {
	long nTemp;
	nTemp = --m_uRefCount;
	ATLASSERT(nTemp >= 0);
	if(nTemp==0)
		delete this;
	return nTemp;
}

HRESULT STDMETHODCALLTYPE HMEditorDropSource::QueryContinueDrag( 
	/* [in] */ BOOL fEscapePressed,
	/* [in] */ DWORD grfKeyState) {
	ATLTRACE( _T("Enter HMEditorDropSource::QueryContinueDrag ") );
	if(fEscapePressed) {
		ATLTRACE( _T("DRAGDROP_S_CANCEL\n") );
		return DRAGDROP_S_CANCEL;
	}
	if(!(grfKeyState & (MK_LBUTTON|MK_RBUTTON)))
	{
		m_bDropped = true;
		ATLTRACE( _T("DRAGDROP_S_DROP\n") );
		return DRAGDROP_S_DROP;
	}

	ATLTRACE( _T("S_OK\n") );
	return S_OK;
}

HRESULT STDMETHODCALLTYPE HMEditorDropSource::GiveFeedback( 
	/* [in] */ DWORD dwEffect) {
	ATLTRACE( _T("Enter HMEditorDropSource::GiveFeedback\n") );
	
	return DRAGDROP_S_USEDEFAULTCURSORS;
}