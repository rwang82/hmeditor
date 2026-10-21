#include "stdafx.h"
#include "HMEditorEnumFormatEtc.h"
#include <assert.h>

HMEditorEnumFormateEtc::HMEditorEnumFormateEtc( const formatetc_container_type& containerFormateETC ) 
: m_iCur( 0 )
, m_uRefCount( 0 ) {
	formatetc_container_type::const_iterator citFETC, ciendFETC;
	FORMATETC* pFmtETCNew = NULL;
	
	ciendFETC = containerFormateETC.end();
	for ( citFETC = containerFormateETC.begin(); citFETC!=ciendFETC; ++citFETC ) {
		pFmtETCNew = new FORMATETC();
		memcpy( pFmtETCNew, (*citFETC), sizeof( FORMATETC ) );
		m_containerFormatETC.push_back( pFmtETCNew );
	}
}

HMEditorEnumFormateEtc::~HMEditorEnumFormateEtc() {
	assert( m_uRefCount == 0 );
	_ClearFormatETC();
}


STDMETHODIMP  HMEditorEnumFormateEtc::QueryInterface(REFIID refiid, void FAR* FAR* ppv)
{
	ATLTRACE("CEnumFormatEtc::QueryInterface()\n");
	*ppv = NULL;
	if (IID_IUnknown==refiid || IID_IEnumFORMATETC==refiid)
		*ppv=this;

	if (*ppv != NULL)
	{
		((LPUNKNOWN)*ppv)->AddRef();
		return S_OK;
	}
	return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) HMEditorEnumFormateEtc::AddRef(void)
{
	ATLTRACE("CEnumFormatEtc::AddRef()\n");
	return ++m_uRefCount;
}

STDMETHODIMP_(ULONG) HMEditorEnumFormateEtc::Release(void)
{
	ATLTRACE("CEnumFormatEtc::Release()\n");
	long nTemp = --m_uRefCount;
	ATLASSERT(nTemp >= 0);
	
	return nTemp; 
}

STDMETHODIMP HMEditorEnumFormateEtc::Next( ULONG celt,LPFORMATETC lpFormatEtc, ULONG FAR *pceltFetched)
{
	ATLTRACE("CEnumFormatEtc::Next()\n");
	if(pceltFetched != NULL)
		*pceltFetched=0;

	ULONG cReturn = celt;

	if(celt <= 0 || lpFormatEtc == NULL || m_iCur >= m_containerFormatETC.size())
		return S_FALSE;

	if(pceltFetched == NULL && celt != 1) // pceltFetched can be NULL only for 1 item request
		return S_FALSE;

	while (m_iCur < m_containerFormatETC.size() && cReturn > 0)
	{
		*lpFormatEtc++ = *m_containerFormatETC[m_iCur++];
		--cReturn;
	}
	if (pceltFetched != NULL)
		*pceltFetched = celt - cReturn;

	return (cReturn == 0) ? S_OK : S_FALSE;
}

STDMETHODIMP HMEditorEnumFormateEtc::Skip(ULONG celt)
{
	ATLTRACE("CEnumFormatEtc::Skip()\n");
	if((m_iCur + int(celt)) >= m_containerFormatETC.size())
		return S_FALSE;
	m_iCur += celt;
	return S_OK;
}

STDMETHODIMP HMEditorEnumFormateEtc::Reset(void)
{
	ATLTRACE("CEnumFormatEtc::Reset()\n");
	m_iCur = 0;
	return S_OK;
}

STDMETHODIMP HMEditorEnumFormateEtc::Clone(IEnumFORMATETC FAR * FAR*ppCloneEnumFormatEtc)
{
	ATLTRACE("CEnumFormatEtc::Clone()\n");
	if(ppCloneEnumFormatEtc == NULL)
		return E_POINTER;

	HMEditorEnumFormateEtc *newEnum = new HMEditorEnumFormateEtc( m_containerFormatETC );
	if(newEnum ==NULL)
		return E_OUTOFMEMORY;  	
	newEnum->AddRef();
	newEnum->m_iCur = m_iCur;
	*ppCloneEnumFormatEtc = newEnum;
	return S_OK;
}

void HMEditorEnumFormateEtc::_ClearFormatETC() {
	formatetc_container_type::iterator itFmtETC, iendFMTETC;
	FORMATETC* pFmtETC = NULL;

	iendFMTETC = m_containerFormatETC.end();
	for ( itFmtETC = m_containerFormatETC.begin(); itFmtETC!=iendFMTETC; ++itFmtETC ) {
		pFmtETC = (*itFmtETC);
		delete pFmtETC;
		pFmtETC = NULL;
	}
	m_containerFormatETC.clear();
}