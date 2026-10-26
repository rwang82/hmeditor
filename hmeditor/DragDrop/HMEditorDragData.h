#ifndef __HMEDITORDRAGDATA_H__
#define __HMEDITORDRAGDATA_H__
#include "objidl.h"
#include <deque>

class HMEditorDragData : public IDataObject {
public:
	typedef std::deque< FORMATETC* > formatetc_container_type;
	typedef std::deque< STGMEDIUM* > stgmedium_container_type;

public:
	HMEditorDragData();
	virtual ~HMEditorDragData();

	// interface of IUnknown.
public:
	virtual HRESULT STDMETHODCALLTYPE QueryInterface( 
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ __RPC__deref_out void __RPC_FAR *__RPC_FAR *ppvObject);

	virtual ULONG STDMETHODCALLTYPE AddRef( void);

	virtual ULONG STDMETHODCALLTYPE Release( void);

	// interface of IDataObject.
public:
	virtual /* [local] */ HRESULT STDMETHODCALLTYPE GetData( 
		/* [unique][in] */ FORMATETC *pformatetcIn,
		/* [out] */ STGMEDIUM *pmedium);

	virtual /* [local] */ HRESULT STDMETHODCALLTYPE GetDataHere( 
		/* [unique][in] */ FORMATETC *pformatetc,
		/* [out][in] */ STGMEDIUM *pmedium);

	virtual HRESULT STDMETHODCALLTYPE QueryGetData( 
		/* [unique][in] */ __RPC__in_opt FORMATETC *pformatetc);

	virtual HRESULT STDMETHODCALLTYPE GetCanonicalFormatEtc( 
		/* [unique][in] */ __RPC__in_opt FORMATETC *pformatectIn,
		/* [out] */ __RPC__out FORMATETC *pformatetcOut);

	virtual /* [local] */ HRESULT STDMETHODCALLTYPE SetData( 
		/* [unique][in] */ FORMATETC *pformatetc,
		/* [unique][in] */ STGMEDIUM *pmedium,
		/* [in] */ BOOL fRelease);

	virtual HRESULT STDMETHODCALLTYPE EnumFormatEtc( 
		/* [in] */ DWORD dwDirection,
		/* [out] */ __RPC__deref_out_opt IEnumFORMATETC **ppenumFormatEtc);

	virtual HRESULT STDMETHODCALLTYPE DAdvise( 
		/* [in] */ __RPC__in FORMATETC *pformatetc,
		/* [in] */ DWORD advf,
		/* [unique][in] */ __RPC__in_opt IAdviseSink *pAdvSink,
		/* [out] */ __RPC__out DWORD *pdwConnection);

	virtual HRESULT STDMETHODCALLTYPE DUnadvise( 
		/* [in] */ DWORD dwConnection);

	virtual HRESULT STDMETHODCALLTYPE EnumDAdvise( 
		/* [out] */ __RPC__deref_out_opt IEnumSTATDATA **ppenumAdvise);

private:
	void CopyMedium(STGMEDIUM* pMedDest, STGMEDIUM* pMedSrc, FORMATETC* pFmtSrc);

private:
	unsigned int m_uRefCount;
	formatetc_container_type m_containerFormatetc;
	stgmedium_container_type m_containerStgMedium;
};


#endif //__HMEDITORDRAGDATA_H__