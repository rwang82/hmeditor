#include "stdafx.h"
#include "HMEditorDragData.h"
#include "HMEditorEnumFormatEtc.h"
#include <assert.h>

HMEditorDragData::HMEditorDragData()
: m_uRefCount( 0 ) {}

HMEditorDragData::~HMEditorDragData() {
	assert( m_uRefCount == 0 );
}


HRESULT STDMETHODCALLTYPE HMEditorDragData::QueryInterface( 
	/* [in] */ REFIID riid,
	/* [iid_is][out] */ __RPC__deref_out void __RPC_FAR *__RPC_FAR *ppvObject) {

		*ppvObject=NULL;
		if(IsEqualIID(riid,IID_IUnknown))
			*ppvObject=(IUnknown*)this;
		else if(IsEqualIID(riid,IID_IDispatch))
			*ppvObject=(IDispatch*)this;
		else if(IsEqualIID(riid,IID_IDataObject))
			*ppvObject=(IDataObject*)this;
		else
			return E_NOINTERFACE;
		AddRef();
		return 0;
}

ULONG STDMETHODCALLTYPE HMEditorDragData::AddRef( void) {

	return ++m_uRefCount;
}

ULONG STDMETHODCALLTYPE HMEditorDragData::Release( void) {
	long nTemp;
	nTemp = --m_uRefCount;
	ATLASSERT(nTemp >= 0);
	return nTemp;
}


HRESULT STDMETHODCALLTYPE HMEditorDragData::GetData( 
	/* [unique][in] */ FORMATETC *pformatetcIn,
	/* [out] */ STGMEDIUM *pmedium) {
	ATLTRACE("HMEditorDragData::GetData ");
	if(pformatetcIn == NULL || pmedium == NULL) {
		ATLTRACE("failed!\n");
		return E_INVALIDARG;
	}
	pmedium->hGlobal = NULL;
	
	ATLASSERT( m_containerStgMedium.size() == m_containerFormatetc.size() );
	for( unsigned int i=0; i < m_containerFormatetc.size(); ++i )
	{
		if( pformatetcIn->tymed & m_containerFormatetc[i]->tymed &&
			pformatetcIn->dwAspect == m_containerFormatetc[i]->dwAspect &&
			pformatetcIn->cfFormat == m_containerFormatetc[i]->cfFormat )
		{
			CopyMedium( pmedium, m_containerStgMedium[i], m_containerFormatetc[i] );
			ATLTRACE("success!\n");
			return S_OK;
		}
	}

	ATLTRACE("failed!\n");
	return DV_E_FORMATETC;
}

HRESULT STDMETHODCALLTYPE HMEditorDragData::GetDataHere( 
	/* [unique][in] */ FORMATETC *pformatetc,
	/* [out][in] */ STGMEDIUM *pmedium) {
	ATLTRACE("HMEditorDragData::GetDataHere\n");

	return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE HMEditorDragData::QueryGetData( 
	/* [unique][in] */ __RPC__in_opt FORMATETC *pformatetc) {
		ATLTRACE("HMEditorDragData::QueryGetData");
		if(pformatetc == NULL)
			return E_INVALIDARG;

		//support others if needed DVASPECT_THUMBNAIL  //DVASPECT_ICON   //DVASPECT_DOCPRINT
		if (!(DVASPECT_CONTENT & pformatetc->dwAspect))
			return (DV_E_DVASPECT);
		HRESULT  hr = DV_E_TYMED;
		for(unsigned int i = 0; i < m_containerFormatetc.size(); ++i)
		{
			if(pformatetc->tymed & m_containerFormatetc[i]->tymed)
			{
				if(pformatetc->cfFormat == m_containerFormatetc[i]->cfFormat) {
					ATLTRACE(" Success!\n");
					return S_OK;
				}
				else
					hr = DV_E_CLIPFORMAT;
			}
			else
				hr = DV_E_TYMED;
		}
		ATLTRACE(" Failed!\n");
		return hr;
}

HRESULT STDMETHODCALLTYPE HMEditorDragData::GetCanonicalFormatEtc( 
	/* [unique][in] */ __RPC__in_opt FORMATETC *pformatectIn,
	/* [out] */ __RPC__out FORMATETC *pformatetcOut) {
	ATLTRACE("HMEditorDragData::GetCanonicalFormatEtc\n");
	if (pformatetcOut == NULL)
		return E_INVALIDARG;
	return DATA_S_SAMEFORMATETC;
}

HRESULT STDMETHODCALLTYPE HMEditorDragData::SetData( 
	/* [unique][in] */ FORMATETC *pformatetc,
	/* [unique][in] */ STGMEDIUM *pmedium,
	/* [in] */ BOOL fRelease) {
		ATLTRACE("HMEditorDragData::SetData\n");
		if(pformatetc == NULL || pmedium == NULL)
			return E_INVALIDARG;

		ATLASSERT(pformatetc->tymed == pmedium->tymed);
		FORMATETC* fetc=new FORMATETC;
		STGMEDIUM* pStgMed = new STGMEDIUM;

		if(fetc == NULL || pStgMed == NULL)
			return E_OUTOFMEMORY;

		ZeroMemory(fetc,sizeof(FORMATETC));
		ZeroMemory(pStgMed,sizeof(STGMEDIUM));

		*fetc = *pformatetc;
		//m_ArrFormatEtc.Add(fetc);
		m_containerFormatetc.push_back( fetc );

		if(fRelease)
			*pStgMed = *pmedium;
		else
		{
			CopyMedium(pStgMed, pmedium, pformatetc);
		}
		//m_StgMedium.Add(pStgMed);
		m_containerStgMedium.push_back( pStgMed );

		return S_OK;
}

HRESULT STDMETHODCALLTYPE HMEditorDragData::EnumFormatEtc( 
	/* [in] */ DWORD dwDirection,
	/* [out] */ __RPC__deref_out_opt IEnumFORMATETC **ppenumFormatEtc) {
		ATLTRACE("HMEditorDragData::EnumFormatEtc\n");
		if(ppenumFormatEtc == NULL)
			return E_POINTER;

		*ppenumFormatEtc=NULL;
		switch (dwDirection)
		{
		case DATADIR_GET:
			*ppenumFormatEtc= new HMEditorEnumFormateEtc( m_containerFormatetc );
			if(*ppenumFormatEtc == NULL)
				return E_OUTOFMEMORY;
			(*ppenumFormatEtc)->AddRef(); 
			break;

		case DATADIR_SET:
		default:
			return E_NOTIMPL;
			break;
		}

		return S_OK;
}

HRESULT STDMETHODCALLTYPE HMEditorDragData::DAdvise( 
	/* [in] */ __RPC__in FORMATETC *pformatetc,
	/* [in] */ DWORD advf,
	/* [unique][in] */ __RPC__in_opt IAdviseSink *pAdvSink,
	/* [out] */ __RPC__out DWORD *pdwConnection) {
		ATLTRACE("HMEditorDragData::DAdvise\n");
		return OLE_E_ADVISENOTSUPPORTED;
}

HRESULT STDMETHODCALLTYPE HMEditorDragData::DUnadvise( 
	/* [in] */ DWORD dwConnection) {
		ATLTRACE("HMEditorDragData::DUnadvise\n");
		return E_NOTIMPL;
}

HRESULT STDMETHODCALLTYPE HMEditorDragData::EnumDAdvise( 
	/* [out] */ __RPC__deref_out_opt IEnumSTATDATA **ppenumAdvise) {
		ATLTRACE("HMEditorDragData::EnumDAdvise\n");
		return OLE_E_ADVISENOTSUPPORTED;
}

void HMEditorDragData::CopyMedium(STGMEDIUM* pMedDest, STGMEDIUM* pMedSrc, FORMATETC* pFmtSrc)
{
	switch(pMedSrc->tymed)
	{
	case TYMED_HGLOBAL:
		pMedDest->hGlobal = (HGLOBAL)OleDuplicateData(pMedSrc->hGlobal,pFmtSrc->cfFormat, NULL);
		break;
	case TYMED_GDI:
		pMedDest->hBitmap = (HBITMAP)OleDuplicateData(pMedSrc->hBitmap,pFmtSrc->cfFormat, NULL);
		break;
	case TYMED_MFPICT:
		pMedDest->hMetaFilePict = (HMETAFILEPICT)OleDuplicateData(pMedSrc->hMetaFilePict,pFmtSrc->cfFormat, NULL);
		break;
	case TYMED_ENHMF:
		pMedDest->hEnhMetaFile = (HENHMETAFILE)OleDuplicateData(pMedSrc->hEnhMetaFile,pFmtSrc->cfFormat, NULL);
		break;
	case TYMED_FILE:
		pMedSrc->lpszFileName = (LPOLESTR)OleDuplicateData(pMedSrc->lpszFileName,pFmtSrc->cfFormat, NULL);
		break;
	case TYMED_ISTREAM:
		pMedDest->pstm = pMedSrc->pstm;
		pMedSrc->pstm->AddRef();
		break;
	case TYMED_ISTORAGE:
		pMedDest->pstg = pMedSrc->pstg;
		pMedSrc->pstg->AddRef();
		break;
	case TYMED_NULL:
	default:
		break;
	}
	pMedDest->tymed = pMedSrc->tymed;
	pMedDest->pUnkForRelease = NULL;
	if(pMedSrc->pUnkForRelease != NULL)
	{
		pMedDest->pUnkForRelease = pMedSrc->pUnkForRelease;
		pMedSrc->pUnkForRelease->AddRef();
	}
}