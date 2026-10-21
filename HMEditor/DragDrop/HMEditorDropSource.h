#ifndef __HMEDITORDROPSOURCE_H__
#define __HMEDITORDROPSOURCE_H__
#include "oleidl.h"

class HMEditorDropSource : public IDropSource {
public:
	HMEditorDropSource();
	virtual ~HMEditorDropSource();

	// interface of IUnknown
public:
	virtual HRESULT STDMETHODCALLTYPE QueryInterface( 
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ __RPC__deref_out void __RPC_FAR *__RPC_FAR *ppvObject);

	virtual ULONG STDMETHODCALLTYPE AddRef( void);

	virtual ULONG STDMETHODCALLTYPE Release( void);

	// interface of IDropSource.
public:
	virtual HRESULT STDMETHODCALLTYPE QueryContinueDrag( 
		/* [in] */ BOOL fEscapePressed,
		/* [in] */ DWORD grfKeyState);

	virtual HRESULT STDMETHODCALLTYPE GiveFeedback( 
		/* [in] */ DWORD dwEffect);

private:
	unsigned int m_uRefCount;
	bool m_bDropped;
};



#endif //__HMEDITORDROPSOURCE_H__