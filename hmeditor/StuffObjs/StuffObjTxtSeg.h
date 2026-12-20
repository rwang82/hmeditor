#ifndef __STUFFOBJTXTSEG_H__
#define __STUFFOBJTXTSEG_H__
#include "StuffObjBase.h"
#include "CaretObjBase.h"
#include "HMEditorDefs.h"
#include "TxtBreaker.h"
#include <string>
#include "tchar.h"
//
class HMEditorCanvas;
//
struct TxtSegMetaData {
	std::basic_string< TCHAR > m_strTxtSegData;
};
struct TxtSegSelDistrict {
	unsigned int m_uIndexSelCharBegin;
	unsigned int m_uIndexSelCharEnd;
};
//
class HMEDITOR_API CStuffObjTxtSeg : public StuffObjBase {
	friend class CaretObjTxtSeg;
	friend class CCmdInsertTxtDataToTxtSeg;
	friend class CCmdDeleteTxtDataInTxtSeg;
public:
	typedef std::basic_string< TCHAR > string_type;
	typedef std::deque< SHORT > charwidth_container_type; // assume char max width value to 255.
public:
	CStuffObjTxtSeg( const string_type& strTxtData, unsigned int uFontId, COLORREF clrTxt, HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale = ZOOMSCALE_RAW );
	virtual ~CStuffObjTxtSeg();
	
	// interface of SuffObjBase
public: 
	virtual unsigned int GetHeight();
	virtual unsigned int GetLength();
	virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE );
	virtual unsigned int GetType() const { return STUFFOBJTYPE_TXTSEG; }
	virtual unsigned int GetZoomScale() { return m_uZoomScaleCur; };
	virtual BOOL CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const;
	virtual BOOL CloneForwardHalfPart( const PosObjBase* pPosObj, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const;
	virtual BOOL CloneBackwardHalfPart( const PosObjBase* pPosObj, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const;
	virtual void Accept( CDataExportJson* pDataExport ) const;
	virtual BOOL IsJsonExportable() const { return TRUE; }
	virtual void GetAttributes( stuffobjattri_container_type& containerAttri, const HMEditorRoot* pEditorRoot ) const;

protected:
	virtual void _DeleteLocationMetaData( void* pMetaData );
	virtual BOOL _CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData );
	virtual void _MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged );
	virtual void _ClearPickDistrict();
	virtual void _SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot );
	virtual void _SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot );
	virtual CaretObjBase* _CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	virtual PosObjBase* _CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	virtual void _ReleaseSpace();
	virtual BOOL _IsNeedNewCanvasLine( unsigned int uCurPosStart, unsigned int uSpaceOffer, unsigned int uSpaceNeed );
	
public:
	string_type& GetTxtData() { return m_strTxtData; };
	BOOL GetCharLeftPos( unsigned int uCharIndex, unsigned int& uXPosInCanvas, unsigned int& uCLIndex );
	BOOL HitTestChar( unsigned int uLineNum, unsigned int xPosHitInCanvas, unsigned int& uCharIndexHit );
	unsigned int GetFontId() const { return m_uFontId; }
	COLORREF GetTxtClr() const { return m_clrTxt; }

private:
	void _Init( HMEditorCanvas* pEditorCanvas );
	void _Clear();
	void _UpdateAllCharWidth( HMEditorCanvas* pEditorCanvas );
	BOOL _HitTestChar( unsigned int uLineNum, unsigned int xPosHitInCanvas, unsigned int& uCharIndexHit );
	BOOL _HitTestChar( unsigned int uSpaceSum, unsigned int& uIndexChar );
	BOOL _InsertString( unsigned int uPosCharIndex, const string_type& strData );
	BOOL _EraseChar( unsigned int uPosCharIndex, unsigned int uCount, string_type& strDataErased );
	BOOL _GetLength( unsigned int uCharIndexBegin, unsigned int uCharIndexEnd, unsigned int& uLenSum );
	BOOL _GetSelCharIndexBegin( const PosObjBase* pPosObjForward, unsigned int& uPosCharIndex, HMEditorRoot* pEditorRoot ) const;
	BOOL _GetSelCharIndexEnd( const PosObjBase* pPosObjBackward, unsigned int& uPosCharIndex, HMEditorRoot* pEditorRoot ) const;
	BOOL _GetRectByCharRange( unsigned int uCLTopPos, unsigned int uHeight, unsigned int uXPosBegin, unsigned int uCharIndexBegin, unsigned int uCharIndexEnd, RECT& rectDest );
	void _SetFontId( unsigned int uFontId, HMEditorRoot* pEditorRoot );
	void _SetTxtClr( COLORREF clr );
	BOOL _CreateZoomScaledFontId( unsigned int uFontIdOrigin, unsigned int& uFontIdZoomScale );

	
protected:
	string_type m_strTxtData;
	charwidth_container_type m_containerCharWidth;
	unsigned int m_uFontId;
	unsigned int m_uNumCharLocation; // count the number of char have been location.
	// break segments for line breaking (TxtBreaker): SPACE runs, single CJK
	// characters and atomic WORD runs. a segment's width is the sum of its
	// chars' widths, so line decisions and layout advances stay on one
	// number set. kept in lockstep with m_uNumCharLocation.
	TxtBreaker::seg_container_type m_containerSeg;
	std::deque< unsigned int > m_containerSegWidth;
	unsigned int m_uSegLocation; // index of the segment the layout is placing.
	unsigned int m_uLength;
	TxtSegSelDistrict* m_pSelDistrict;
	COLORREF m_clrTxt; //text color
	unsigned int m_uZoomScaleCur;
};




#endif //__STUFFOBJTXTSEG_H__