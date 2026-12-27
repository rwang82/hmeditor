#ifndef __STUFFOBJPICGIF_H__
#define __STUFFOBJPICGIF_H__
#include "StuffObjBase.h"
#include <string>
#include "tchar.h"
#include "HMEditorDefs.h" 
//
class PicGifObject;
//
class HMEDITOR_API CStuffObjPicGif : public StuffObjBase {
	//friend class HMEditorDrawGifEngine;
public:
	typedef std::basic_string< TCHAR > string_type;
public:
	CStuffObjPicGif( const string_type& strFilePath, unsigned int uZoomScale = ZOOMSCALE_RAW );
	virtual ~CStuffObjPicGif();
	
	// interface of StuffObjBase
public:
	virtual unsigned int GetHeight();
	virtual unsigned int GetLength();
	virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE );
	virtual unsigned int GetType() const { return STUFFOBJTYPE_PICGIF; }
	virtual BOOL IsSupportClickPick() { return TRUE; }
	virtual unsigned int GetZoomScale() { return m_uZoomScaleCur; };
	virtual BOOL CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const;
	virtual void Accept( CDataExportJson* pDataExport ) const;
	virtual BOOL IsJsonExportable() const { return TRUE; }
	
protected:
	virtual void _DeleteLocationMetaData( void* pMetaData );
	virtual BOOL _CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData );
	virtual void _MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged );
	virtual void _ClearPickDistrict();
	virtual void _SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot );
	virtual void _SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot );
	virtual void _ReleaseSpace();
	virtual BOOL _IsNeedMoreSpace( unsigned int& uSpaceNeed );
	virtual HCURSOR _GetHCursor();

public:
	unsigned int GetPicGifId() { return m_uPicGifId; };
	BOOL GetPicFilePath( std::basic_string< TCHAR >& tstrImageFilePath );
	// FALSE when the file did not load (missing / unreadable, or a non-GIF
	// routed here): must not enter a document, see CStuffObjPicGdiplus.
	BOOL IsValid() const;
	void Draw1Frame( HMEditorRoot* pEditorRoot, PicGifObject* pPicGifObj, unsigned int uFrameIndex, BOOL bUpdate2View );
	BOOL GetRectInWnd( HMEditorRoot* pEditorRoot, RECT& rcInWnd );
	
private:
	SIZE _GetDisplayPicSize();
	
private:
	unsigned int m_uPicGifId;
	unsigned int m_uLength;
	unsigned int m_uHeight;
	BOOL m_bSelected;
	unsigned int m_uZoomScaleCur;
	unsigned int m_uFrameIndexCur;
};


#endif //__STUFFOBJPICGIF_H__