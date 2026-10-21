#ifndef __PICGIFDEPOSITORY_H__
#define __PICGIFDEPOSITORY_H__
#include "tchar.h"
#include "Gdiplus.h"
#include <xstring>
#include "PicObjBase.h"
//
class PicGifObject : public PicObjBase{
friend class CPicObjDepositoryTS;
	//type define
public:
	typedef std::basic_string< TCHAR > string_type;
public:
	~PicGifObject();
private:
	PicGifObject( const string_type& strFilePath );

	// interface of PicObjBase
public:
	virtual BOOL IsValid();
	virtual SIZE GetSize() { return m_size; }
	virtual unsigned int GetType();

public:
	Gdiplus::Image* GetImage();
	unsigned int GetFrameCount() { return _GetFrameCount(); }
	BOOL GetFrameDelay( unsigned int uFrameIndex, unsigned int& uDelay ) { return _GetFrameDelay( uFrameIndex, uDelay ); }
	BOOL SetCurFrameIndex( unsigned int uFrameIndex ); 
	
private:
	void _Init();
	void _Uninit();
	unsigned int _GetFrameCount() { return m_uFrameCount; }
	BOOL _GetFrameDelay( unsigned int uFrameIndex, unsigned int& uDelay );
	
private:
	Gdiplus::Image* m_pImage;
	SIZE m_size;
	unsigned int m_uFrameCount;
	unsigned int m_uFrameIndexCur;
	Gdiplus::PropertyItem* m_pPropertyItemFrameDelay;
};


#endif //__PICGIFDEPOSITORY_H__