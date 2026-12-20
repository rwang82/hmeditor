#ifndef __STUFFOBJLINEFEED_H__
#define __STUFFOBJLINEFEED_H__
#include "StuffObjBase.h"

class HMEditorCanvas;
class HMEditorLayoutEngine;
class CStuffObjLineFeed : public StuffObjBase {
public:
	CStuffObjLineFeed( HMEditorCanvas* pEditorCanvas, HMEditorLayoutEngine* pEditorLayoutEngine, unsigned int uZoomScale = ZOOMSCALE_RAW );
	virtual ~CStuffObjLineFeed();

	// interface
public:
	virtual unsigned int GetHeight();
	virtual unsigned int GetLength();
	virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE );
	virtual unsigned int GetType() const { return STUFFOBJTYPE_LINEFEED; }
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
	virtual CaretObjBase* _CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	virtual PosObjBase* _CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	virtual BOOL _IsNeedNewCanvasLine( unsigned int uCurPosStart, unsigned int uSpaceOffer, unsigned int uSpaceNeed );
	virtual BOOL _IsNeedMoreSpace( unsigned int& uSpaceNeed );
	virtual BOOL GetBeginPos( unsigned int& uCLIndex, unsigned int& uXPosInCanvas ) const;


private:
	unsigned int m_uHeight;
	HMEditorLayoutEngine* m_pEditorLayoutEngine;
	BOOL m_bSelected;
	unsigned int m_uZoomScaleCur;
};

#endif //__STUFFOBJLINEFEED_H__