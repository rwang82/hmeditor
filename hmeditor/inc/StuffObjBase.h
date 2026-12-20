#ifndef __STUFFOBJBASE_H__
#define __STUFFOBJBASE_H__
#include <deque>
#include "HMEditorDefs.h" 
//
#define STUFFOBJID_INVALID (0)
#define STUFFOBJID_BEGIN (1)
//
struct HMEDITOR_API StuffSegmentLocationInfo {
	unsigned int m_uLineIndex;
	unsigned int m_uPosStart;
	unsigned int m_uSpace;
	void* m_pMetaData;
};
//
class CaretObjBase;
class HMEditorCanvas;
class HMEditorLayoutEngine;
class HMEditorRoot;
class PosObjBase;
class StuffObjAttributeBase;
class CDataExportJson;
struct HMEditorWndMsg;
//
class HMEDITOR_API StuffObjBase {
	friend class HMEditorWMPCursor;
	friend class HMEditorLayoutEngine;
	friend class LineLayoutUtil;
	friend class HMEditorCaretEngine;
	friend class HMEditorPickEngine;
	friend class HMEditorWMPStuffObj;
	friend class CaretObjStone;
public:
	typedef std::deque< StuffSegmentLocationInfo* > slinfo_container_type;
	typedef std::deque< StuffObjAttributeBase* > stuffobjattri_container_type;
public:
	StuffObjBase();
	virtual ~StuffObjBase();
	
	// interface
public:
	virtual unsigned int GetHeight() = 0;
	virtual unsigned int GetLength() = 0;
	virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE ) = 0;
	virtual unsigned int GetZoomScale() = 0;
	virtual BOOL CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const { return FALSE; };
	virtual BOOL CloneForwardHalfPart( const PosObjBase* pPosObj, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const;
	virtual BOOL CloneBackwardHalfPart( const PosObjBase* pPosObj, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const;
	
public:
	virtual unsigned int GetType() const { return STUFFOBJTYPE_UNKNOWN; }
	virtual BOOL IsSupportClickPick() { return FALSE; }
	virtual void Accept( CDataExportJson* pDataExport ) const {};
	// TRUE for the types the JSON exchange carries: the built-ins, or a custom
	// object that overrides Accept while its host registered an import factory
	// for its type string (Gateway::RegStuffObjCreator). The drag-move guard
	// asks this: an object that cannot travel through the drag data (the JSON
	// export) must not be moved, it would be lost
	virtual BOOL IsJsonExportable() const { return FALSE; };
	virtual BOOL GetBeginPos( unsigned int& uCLIndex, unsigned int& uXPosInCanvas ) const;
	virtual BOOL GetEndPos( unsigned int& uCLIndex, unsigned int& uXPosInCanvas ) const;
	// after get containerAttri, the outside user need to clear all data in containerAttri.
	virtual void GetAttributes( stuffobjattri_container_type& containerAttri, const HMEditorRoot* pEditorRoot ) const {};
	
protected:
	virtual void _DeleteLocationMetaData( void* pMetaData ) = 0;
	virtual BOOL _CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData ) = 0;
	virtual void _MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged ) = 0;
	virtual void _ClearPickDistrict() = 0;
	virtual void _SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot ) = 0;
	virtual void _SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot ) = 0;
	
protected:
	virtual CaretObjBase* _CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	virtual PosObjBase* _CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	virtual BOOL _IsNeedNewCanvasLine( unsigned int uCurPosStart, unsigned int uSpaceOffer, unsigned int uSpaceNeed );
	virtual void _ReleaseSpace();
	virtual BOOL _IsNeedMoreSpace( unsigned int& uSpaceNeed );
	virtual void _OnWndMsg( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot ){};
	virtual HCURSOR _GetHCursor() { return NULL; }
	
public:
	unsigned int GetId() const { return m_idStuffObj; };
	BOOL HitTest( unsigned int uLineNum, unsigned int uXPosInCanvas ) const;
	const StuffSegmentLocationInfo* GetSSLInfoByCLIndex( unsigned int uLineNum ) const;
	unsigned int GetSSLInfoCount() const { return m_containerSLInfo.size(); }
	StuffSegmentLocationInfo* GetSSLInfo( unsigned int uIndexSSLInfo );
	CaretObjBase* CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	PosObjBase* CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	BOOL IsInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot ) const;
	void SetAttributes( const stuffobjattri_container_type& containerAttri, HMEditorRoot* pEditorRoot );
	
protected:
	BOOL _GetRect( HMEditorLayoutEngine* pEditorLayoutEngine, const StuffSegmentLocationInfo* pSLInfo, RECT& rect );
	BOOL _GetSSLInfoByCLIndex( unsigned int uIndexCLInfo, StuffSegmentLocationInfo** ppSSLInfo );
	BOOL _HitTest( unsigned int uLineNum, unsigned int uXPosInCanvas ) const;
	BOOL _HitTest( unsigned int uCLIndexForward, unsigned int uXPosForward, unsigned int uCLIndexBackward, unsigned int uXPosBackward ) const;
	
private:
	BOOL _EatSpace( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat );
	unsigned int _allocateId();
	
protected:
	unsigned int m_idStuffObj;
	slinfo_container_type m_containerSLInfo;
};

#endif //__STUFFOBJBASE_H__