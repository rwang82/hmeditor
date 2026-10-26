#ifndef __PICOBJBASE_H__
#define __PICOBJBASE_H__
#include <string>
#include "tchar.h"
//
class PicObjBase {
	//type define
public:
	typedef std::basic_string< TCHAR > string_type;
public:
	PicObjBase( const string_type& strFilePath ) {
		m_strFilePath = strFilePath;
	};
	virtual ~PicObjBase() {};

	// interface of PicObjBase.
public:
	virtual BOOL IsValid() = 0;
	virtual SIZE GetSize() = 0;
	virtual unsigned int GetType() = 0;

public:
	const TCHAR* GetFilePath() { return m_strFilePath.c_str(); }

protected:
	string_type m_strFilePath;
};

#endif //__PICOBJBASE_H__