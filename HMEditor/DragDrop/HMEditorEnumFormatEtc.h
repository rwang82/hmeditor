#ifndef __HMEDITORENUMFORMATETC_H__
#define __HMEDITORENUMFORMATETC_H__
#include "objidl.h"
#include <deque>

class HMEditorEnumFormateEtc : public IEnumFORMATETC{
public:
	typedef std::deque< FORMATETC* > formatetc_container_type;

public:
	HMEditorEnumFormateEtc( const formatetc_container_type& containerFormateETC );
	virtual ~HMEditorEnumFormateEtc();

public:
	//IUnknown members
	STDMETHOD(QueryInterface)(REFIID, void FAR* FAR*);
	STDMETHOD_(ULONG, AddRef)(void);
	STDMETHOD_(ULONG, Release)(void);

	//IEnumFORMATETC members
	STDMETHOD(Next)(ULONG, LPFORMATETC, ULONG FAR *);
	STDMETHOD(Skip)(ULONG);
	STDMETHOD(Reset)(void);
	STDMETHOD(Clone)(IEnumFORMATETC FAR * FAR*);

private:
	void _ClearFormatETC();

private:
	formatetc_container_type m_containerFormatETC;
	unsigned int m_iCur;
	unsigned int m_uRefCount;
};


#endif //__HMEDITORENUMFORMATETC_H__