#ifndef __HMEDITORLAYOUTENGINE_H__
#define __HMEDITORLAYOUTENGINE_H__
#include <deque>
#include "PatternObserver.h"
#include "HMEditorDefs.h"
//
class StuffObjBase;
class HMEditorRoot;
class PosObjBase;
//
struct CanvasLineInfo {
	typedef unsigned int stuffobj_Id_type;
	typedef std::deque< stuffobj_Id_type > stuffobjid_container_type;
	CanvasLineInfo();
	~CanvasLineInfo();

	stuffobjid_container_type m_containerStuffObjId;
	unsigned int m_uCLTopPos;
	unsigned int m_uHeight;
	unsigned int m_uEndPosition;
};
//
class HMEDITOR_API HMEditorLayoutEngine : public HMObserver, public HMSubject {
	friend class StuffObjBase;
	friend class HMEditorCaretEngine;
	friend class HMEditorPickEngine;
public:
	typedef std::deque< CanvasLineInfo* > canvaslineinfo_container_type;
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	typedef std::deque< unsigned int > stuffobjid_container_type;
public:
	HMEditorLayoutEngine( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorLayoutEngine();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
public:
	BOOL CalcNewStuffObjPosition( StuffObjBase* pStuffObj );
	BOOL ReCalcStuffObjPosition( unsigned int uStuffObjId );
	BOOL CalcAllStuffObjPosition( unsigned int uNewCanvasWidth );
	unsigned int GetCanvasLineCount() const;
	BOOL GetLineTopPositon( unsigned int uIndexLine, unsigned int& uLineTopPos ) const;
	CanvasLineInfo* GetCanvasLineInfo( unsigned int uIndexCLI );
	BOOL HitTest( unsigned int uYPosInCanvas, const CanvasLineInfo** ppCLInfo, unsigned int* puIndexCanvasLine = NULL ) const;
	BOOL HitTest( unsigned int uIndexCL, unsigned int uXPosInCanvas, StuffObjBase** ppStuffObj );
	CanvasLineInfo* GetEndLineInfo();
	BOOL CalcAllStuffObjTotalHeight( unsigned int uCanvasWidthDest, unsigned int& uStuffObjTotalHeightCalc );
	unsigned int GetCurAllStuffObjTotalHeight() { return m_uStuffObjTotalHeight; }
	void GetAllStuffObjIdInLayoutEngine( stuffobjid_container_type& containerStuffObjId );
	unsigned int GetStuffObjCountInLayoutEngine();
	BOOL IsStuffObjHere( unsigned int uStuffObjId );
	BOOL CreatePosObj( unsigned int uXPosInCanvas, unsigned int uYPosInCanvas, PosObjBase** ppPosObjNew );

protected:
	BOOL _CalcNewStuffObjPosition( StuffObjBase* pStuffObj, unsigned int uCanvasWidth );
	CanvasLineInfo* _GetEndLineInfo();
	CanvasLineInfo* _PushBackNewLine();
	void _Init();
	void _Reset( BOOL bEraseBk = TRUE );
	void _Clear();
	CanvasLineInfo* _GetCanvasLineInfo( unsigned int uIndexCLI );
	BOOL _GetLineTopPosition( unsigned int uIndexLine, unsigned int& uLineTopPos ) const;
	BOOL _GetLineTopPosition( const CanvasLineInfo* pLineInfo, unsigned int& uLineTopPos ) const;
	BOOL _LineInfo2LineIndex( const CanvasLineInfo* pLineInfo, unsigned int& uLineIndex ) const;
	BOOL _GetCanvasWidth( unsigned int& uCanvasWidth );
	BOOL _CalcCanvasHeight( unsigned int& uCanvasHeight ) const;
	BOOL _CalcStuffObjTotalHeight( unsigned int& uTotalHeight ) const;
	BOOL _EraseStuffObjPosition( StuffObjBase* pStuffObj );
	BOOL _EraseStuffObjPosition( const stuffobjid_container_type& containerStuffObjIdNeedErase );
	BOOL _Get1stCLInfoByStuffObjId( unsigned int idStuffObj, CanvasLineInfo** ppCLInfo, unsigned int& uIndexCLInfo );
	BOOL _ClearBackwardStuffObjPosInfo( unsigned int idStuffObjStartClear );
	BOOL _ClearBackwardStuffObjPosInfoByIndex( unsigned int uIndexStuffObjStartClear );
	void _ReCalcCanvasLineHeight( CanvasLineInfo* pCLInfo );
	void _CalcStuffObjPosition( stuffobj_container_type& containerStuffObj );
	void _FlushUselessBackground();
	BOOL _HitTest( unsigned int uYPosInCanvas, const CanvasLineInfo** ppCLInfo, unsigned int* puIndexCanvasLine = NULL ) const;
	BOOL _HitTest( unsigned int uIndexCL, unsigned int uXPosInCanvas, StuffObjBase** ppStuffObj );
	void _GetAllStuffObjIdInLayoutEngine( stuffobjid_container_type& containerStuffObjId );
	BOOL _GetBackwardStuffObjIds( unsigned int idStuffObjIdStart, stuffobjid_container_type& containerStuffObjId ) const;
	BOOL _IsStuffObjHere( unsigned int uStuffObjId );
	BOOL _MatchStuffObjId( const stuffobjid_container_type& containerStuffObjId, unsigned int& uCLIndex1st, unsigned int& uStuffObjId1st ) const;

private:
	void _OnHMEDITORVIEW_EVENT_MOVE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_INSERT_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_ZOOMSCALE_CHANGE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

protected:
	canvaslineinfo_container_type m_containerCanvasLineInfo;
	HMEditorRoot* m_pEditorRoot;
	mutable unsigned int m_uStuffObjTotalHeight;
	unsigned int m_uZoomScaleCur;
};

#endif //__HMEDITORLAYOUTENGINE_H__