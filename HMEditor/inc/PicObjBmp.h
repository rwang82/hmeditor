#ifndef __PICBMPOBJ_H__
#define __PICBMPOBJ_H__
#include <string>
#include "tchar.h"
#include "PicObjBase.h"

class PicBmpObject : public PicObjBase {
	friend class CPicObjDepository;
	//type define
public:
	typedef std::basic_string< TCHAR > string_type;
public:
	~PicBmpObject();
private:
	PicBmpObject( const string_type& strFilePath );

	// interface of 
public:
	virtual BOOL IsValid();
	virtual SIZE GetSize() { return m_size; }
	virtual unsigned int GetType();

public:
	HBITMAP GetHBITMAP() { return m_hBitmap; };

private:
	HBITMAP m_hBitmap;
	SIZE m_size;
};

#endif //__PICBMPOBJ_H__


