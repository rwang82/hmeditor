#ifndef __PICOBJGDIPLUS_H__
#define __PICOBJGDIPLUS_H__
#include <string>
#include "tchar.h"
#include "PicObjBase.h"
#include "Gdiplus.h"

class PicGdipObject : public PicObjBase  {
	friend class CPicObjDepositoryTS;
	//type define
public:
	typedef std::basic_string< TCHAR > string_type;
public:
	~PicGdipObject();
private:
	PicGdipObject( const string_type& strFilePath );

	// interface of PicObjBase
public:
	virtual BOOL IsValid();
	virtual SIZE GetSize() { return m_size; }
	virtual unsigned int GetType();

public:
	Gdiplus::Image* GetImage();

private:
	void _Init();
	void _Uninit();

private:
	Gdiplus::Image* m_pImage;
	SIZE m_size;
};




#endif //__PICOBJGDIPLUS_H__