#ifndef __HMEDITORGATEWAY_H__
#define __HMEDITORGATEWAY_H__
#include "HMEditorDefs.h" 
#include "PositionObj.h"
#include <map>
#include <deque>
#include <string>
//
class HMEditorRoot;
class PosObjBase;
class CPosObjTxtSeg;
class CPosObjStone;
class CPosObjBegin;
class StuffObjBase;
class StuffObjAttributeBase;
class CanvasMonitor;
class EditorWndMsgHook;
class CaretMonitor;
class HMEditorCanvas;
struct HMEditorWndMsg;
class HMEditorDropTarget;
class CDataImportJson;
namespace Json {
	class Value;
};
//////////////////////////////////////////////////////////////////////////
//
typedef void HMEDITOR_API (*fnCanvasSizeChangeCallbackType)( void* pCSCCParam );
//////////////////////////////////////////////////////////////////////////
//
typedef void HMEDITOR_API (*fnViewLTOriginChangeCallbackType)( void* pCSCCParam );
//////////////////////////////////////////////////////////////////////////
//
typedef void HMEDITOR_API (*pfnWndMsgMonitorType)( HMEditorWndMsg* pWndMsg, void* pWMMParam );
//////////////////////////////////////////////////////////////////////////
//
typedef void HMEDITOR_API (*fnCaretObjChangingCallbackType)( const PosObjBase* pCaretPosOld, const PosObjBase* pCaretPosNew, void* pCOCCParam );
//////////////////////////////////////////////////////////////////////////
// To continue enumeration, the callback function must return TRUE; to stop enumeration, it must return FALSE. 
typedef BOOL HMEDITOR_API (*fnEnumStuffObjProcType)( const StuffObjBase* pStuffObj, void* pParam );
//////////////////////////////////////////////////////////////////////////
//
typedef BOOL HMEDITOR_API (*fnCreateStuffObjType)( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson );
//
class HMEDITOR_API HMEditorGateway {
	friend class CanvasMonitor;
	friend class HMEditor;
public:
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	typedef std::deque< StuffObjAttributeBase* > stuffobjattri_container_type;

public:
	virtual ~HMEditorGateway();
private:
	HMEditorGateway( HMEditorRoot* pEditorRoot );
	
public:
	const HMEditorRoot* GetEditorRoot() const;
	HMEditorRoot* GetEditorRoot();
	BOOL CreateCurCaretPosObj( PosObjBase** ppPosObj );
	void DestroyPosObj( PosObjBase* pPosObj );
	BOOL InsertStuffObj( const PosObjBase* pPosObj, StuffObjBase* pStuffObjInsert );
	BOOL InsertStuffObjs( const PosObjBase* pPosObj, StuffObjBase* aryStuffObj[], unsigned int uStuffObjCount );
	BOOL InsertRawTxtData( const PosObjBase* pPosObj, unsigned int uFontId, COLORREF txtClr, const TCHAR* szRawData );
	BOOL InsertJsonData( const PosObjBase* pPosObj, const std::string& strDataJson );
	BOOL HasStuffObj( unsigned int idStuffObj );
	unsigned int GetStuffObjCount();
	BOOL DelStuffObjs( unsigned int uStuffObjIndex, unsigned int uStuffObjCount );
	void SetNewCaretPos( const PosObjBase* pPosObj );
	void SetNewCaretPos( const POINT& ptInClient );
	void UpdateCaretPos();
	//
	BOOL CalcAllStuffObjTotalHeight( unsigned int uWidthCanvas, unsigned int& uHeightCalc );
	unsigned int GetCurAllStuffObjTotalHeight();
	SIZE GetCanvasSize();
	// Move() defers the width-change relayout by a short debounce during interactive
	// resize; call this to settle it immediately, e.g. before querying canvas size /
	// content height when up-to-date values are required.
	void FlushPendingLayout();
	//
	BOOL SetViewLTOriginInCanvas( POINT ptInCanvas );
	POINT GetViewLTOriginInCanvas();
	//
	unsigned int RegCSCCItem( fnCanvasSizeChangeCallbackType pfnCSCCProc, void* pCSCCParam );
	void UnRegCSCCItem( unsigned int idCSCC );
	//
	unsigned int RegVLTOCCItem( fnViewLTOriginChangeCallbackType pfnVLTOCCProc, void* pVLTOCCParam );
	void UnRegVLTOCCItem( unsigned int idVLTOCC );
	//
	unsigned int RegWMMItem( pfnWndMsgMonitorType pfnWMMProc, void* pWMMParam );
	void UnRegWMMItem( unsigned int idWMM );
	//
	unsigned int RegCOCCItem( fnCaretObjChangingCallbackType pfnCOCCProc, void* pCOCCParam );
	void UnRegCOCCItem( unsigned int idCOCC );
	//
	// lets a custom object type take part in JSON import: the factory builds it
	// from its "data" node, exactly the way the four built-in types are built.
	// Pair it with the object's Accept override on the export side (and
	// IsJsonExportable). The registry lives on the editor instance: register
	// on every editor that may receive such JSON (paste, drop, InsertJsonData)
	BOOL RegStuffObjCreator( const std::string& strDataType, fnCreateStuffObjType pfnStuffObjCreator );
	//
	BOOL IsViewOriginEngineInNeutralGear();
	void SetViewOriginEngineNeutralGear( BOOL bSet );
	//
	BOOL MoveViewLines( int nLineNumMoveStep, BOOL bPaint = TRUE );
	//
	BOOL GetPickRange( const PosObjBase** ppPosObjForward, const PosObjBase** ppPosObjBackward );
	BOOL DelStuffObjsPicked();
	//
	BOOL IsFocusOwner( ENUMFOCUSTYPE eFocusType );
	BOOL HasFocusOwner( ENUMFOCUSTYPE eFocusType );
	//
	void EnumStuffObjs( fnEnumStuffObjProcType pfnEnumStuffObjProc, void* pEnumStuffObjsParam );
	HMEditorCanvas* GetCanvas();
	//
	BOOL ExportDataJson( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, char* pDataExportJsonBuf, unsigned int& uBufSize );
	//
	void SetAttributes( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, const stuffobjattri_container_type& containerAttri, BOOL bSetPickState );
	//
	void ClearCmdCache();
	// clear the whole document at runtime: drop undo/redo commands first
	// (they may own or reference document objects), then erase all objects
	// through the event-firing path.
	void ClearAllContent();
	//
	void HoldKeyboardInputFocus();
	BOOL IsPhyCaretVisible();
	void SetPhyCaretVisible( BOOL bShow );
	//
	void SetEnterNeedCtrl( BOOL bNeedCtrl );
	//
	void SetReadOnly( BOOL bReadOnly );
	BOOL IsReadOnly();
	//
	BOOL GetCurCaretHitTestStuffObj( const StuffObjBase** ppStuffObjHitTest );
	//
	BOOL GetCurCursorHitTestStuffObj( const StuffObjBase** ppStuffObjHitTest );
	//
	unsigned int GetCanUndoCmdCount();
	//
	unsigned int GetCanRedoCmdCount();
	//
	void DoUndoCmd();
	//
	void DoRedoCmd();
	//
	void DoCopy();
	void DoPaste();
	void DoCut();
	void PickAll();
	//
	void SetImageCacheTmpDirPath( const std::basic_string< TCHAR >& tstrImageCacheTmpDirPath );
	//
	HMEditorDropTarget* GetDropTarget() { return m_pEditorDropTarget; }
	//
	BOOL CreatePosObj( unsigned int uXPosInCanvas, unsigned int uYPosInCanvas, PosObjBase** ppPosObjNew );

private:
	void _Init();

private:
	HMEditorRoot* m_pEditorRoot;
	CanvasMonitor* m_pCanvasMonitor;
	EditorWndMsgHook* m_pEditorWndMsgHook;
	CaretMonitor* m_pCaretMonitor;
	HMEditorDropTarget* m_pEditorDropTarget;
};



#endif //__HMEDITORGATEWAY_H__