#ifndef __STUFFOBJTAB_H__
#define __STUFFOBJTAB_H__
#include "StuffObjBase.h"
//
class HMEditorCanvas;
class HMEditorLayoutEngine;
//
class HMEDITOR_API CStuffObjTab : public StuffObjBase {
public:
	CStuffObjTab( unsigned int uFontId, HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale = ZOOMSCALE_RAW );
	virtual ~CStuffObjTab();

	// interface
public:
	virtual unsigned int GetHeight();
	virtual unsigned int GetLength();
	virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE );
	virtual unsigned int GetType() const { return STUFFOBJTYPE_TAB; }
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

protected:
	virtual BOOL _IsNeedNewCanvasLine( unsigned int uCurPosStart, unsigned int uSpaceOffer, unsigned int uSpaceNeed );

private:
	void _UpdateLength( HMEditorCanvas* pEditorCanvas );
	BOOL _CreateZoomScaledFontId( unsigned int uFontIdOrigin, unsigned int& uFontIdZoomScale );
	void _SetFontId( unsigned int uFontIdNew, HMEditorRoot* pEditorRoot );


private:
	unsigned int m_uFontId;
	unsigned int m_uLength;
	unsigned int m_uRawLength;
	BOOL m_bSelected;
	unsigned int m_uZoomScaleCur;
};


#endif //__STUFFOBJTAB_H__