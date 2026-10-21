#ifndef __HMSBIADEFAULT_H__
#define __HMSBIADEFAULT_H__
#include "HMScrollBarImageAdaptorBase.h"
#include <string>
#include "tchar.h"
#include "Gdiplus.h"
#include "HMEditorDefs.h"

class HMEDITOR_API HMSBIADefault : public HMScrollBarImageAdaptorBase {
public:
	typedef std::basic_string< TCHAR > string_type;

public:
	HMSBIADefault( const string_type& strRawImagePath );
	virtual ~HMSBIADefault();

	// interface of HMScrollBarImageAdaptorBase
public:
	virtual void DrawScrollBar( HDC hDC, HMScrollBar* pScrollBar );
	virtual BOOL CalcWidthRaw( unsigned int& uWidthRaw );
	virtual BOOL CalcBtnStartThick( unsigned int& uThick );
	virtual BOOL CalcBtnEndThick( unsigned int& uThick );
	
private:
	void _Init();
	void _UnInit();
	void _GetRawImagePartBackground( RECT& rcDest );
	void _GetRawImagePartBtnStart( RECT& rcDest, HMScrollBar* pScrollBar );
	void _GetRawImagePartBtnEnd( RECT& rcDest, HMScrollBar* pScrollBar );
	void _GetRawImagePartBtnThumb( RECT& rcDest, HMScrollBar* pScrollBar );
	void _GetRawImagePartBtnStartNor( RECT& rcDest );
	void _GetRawImagePartBtnStartHov( RECT& rcDest );
	void _GetRawImagePartBtnStartPre( RECT& rcDest );
	void _GetRawImagePartBtnEndNor( RECT& rcDest );
	void _GetRawImagePartBtnEndHov( RECT& rcDest );
	void _GetRawImagePartBtnEndPre( RECT& rcDest );
	void _GetRawImagePartBtnThumbNor( RECT& rcDest );
	void _GetRawImagePartBtnThumbHov( RECT& rcDest );
	void _GetRawImagePartBtnThumbPre( RECT& rcDest );

private:
	string_type m_strRawImagePath;
	Gdiplus::Image* m_pImage;
	SIZE m_sizeImage;
};


#endif //__HMSBIADEFAULT_H__