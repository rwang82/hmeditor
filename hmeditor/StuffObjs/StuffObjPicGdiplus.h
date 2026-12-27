#ifndef __STUFFOBJPICGDIPLUS_H__
#define __STUFFOBJPICGDIPLUS_H__
#include "StuffObjBase.h"
#include <string>
#include "tchar.h"
#include "HMEditorDefs.h" 

class HMEDITOR_API CStuffObjPicGdiplus : public StuffObjBase {
	typedef std::basic_string< TCHAR > string_type;
public:
	CStuffObjPicGdiplus( const string_type& strFilePath, unsigned int uZoomScale = ZOOMSCALE_RAW );
	virtual ~CStuffObjPicGdiplus();
	
	// interface of StuffObj
public:
	virtual unsigned int GetHeight();
	virtual unsigned int GetLength();
	virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE );
	virtual unsigned int GetType() const { return STUFFOBJTYPE_PICGDIPLUS; }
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
	BOOL GetPicFilePath( std::basic_string< TCHAR >& tstrImageFilePath );
	// FALSE when the file did not load (missing / unreadable, or a GIF routed
	// here): such an object must not enter a document, the insert paths refuse
	// it (HMEditorData::IsStuffObjInsertable). Non-virtual on purpose - no
	// vtable change for hosts deriving from StuffObjBase.
	BOOL IsValid() const;

private:
	void _Init();
	SIZE _GetDisplayPicSize();

private:
	unsigned int m_uPicObjId;
	unsigned int m_uLength;
	unsigned int m_uHeight;
	BOOL m_bSelected;
	SIZE m_sizeRawPic;
	unsigned int m_uZoomScaleCur;
};



#endif //__STUFFOBJPICGDIPLUS_H__