#ifndef __HMEDITORSCROLLABLE_H__
#define __HMEDITORSCROLLABLE_H__
#include "HMEditorDefs.h" 
#include "WndMsgSinkBase.h"
#include "HMEditorGateway.h"
#include "HMScrollBarImageAdaptorBase.h"
//
class HMEditor;
class HMEditorRoot;
class HMEditorGateway;
class HMScrollBar;
class PosObjBase;
struct HMEditorWndMsg;
struct HMSBWndMsg;
extern enum ENUMSBDISTRICT;
//
class HMEDITOR_API HMEditorScrollable {
public:
	HMEditorScrollable();
	virtual ~HMEditorScrollable();

public:
	WndMsgSinkBase* GetWndMsgSink();
	HMEditorGateway* GetGateway();
	void AttachWindow( HWND hWnd );
	void Move( int X, int Y, int nWidth, int nHeight );
	void GetRect( RECT& rect );
	void UpdateView( HDC hDC, const RECT& rectInWnd );
	void SetWheelScrollLines( unsigned int uScrollLines );
	HMScrollBarImageAdaptorBase* SetScrollBarImageAdaptor( HMScrollBarImageAdaptorBase* pImageAdaptorNew );

private:
	void _On_WM_LBUTTONDOWN( HMSBWndMsg* pWndMsg );
	void _On_WM_LBUTTONUP( HMSBWndMsg* pWndMsg );
	void _On_WM_KILLFOCUS( HMSBWndMsg* pWndMsg );
	void _On_WM_MOUSEWHEEL( HMSBWndMsg* pWndMsg );

private:
	void _Init();
	void _UnInit();
	BOOL _CalcBtnThumbThickV( unsigned int uViewHeight, unsigned int uAllStuffObjTotalHeight, HMScrollBar* pScrollBar, unsigned int& uBtnThumbThickCalc );
	void _FoldScrollBar();
	void _UnFoldScrollBar( BOOL bDrawScrollBar = FALSE );
	BOOL _IsOwnCaret();
	BOOL _IsDealMouseWheel();

private:
	static void CanvasSizeChangeCallback( void* pCSCCParam );
	static void ViewLTOriginChangeCallback( void* pVLTOCCParam );
	static void SBCurPosChangeCallback( HMScrollBar* pScrollBar, int nCurPos, void* pSPCCParam );
	static void SBLBtnDownCallback( HMScrollBar* pScrollBar, ENUMSBDISTRICT eSBDistrict, void* pSBLBDCParam );
	static void WndMsgMonitorCallback( HMEditorWndMsg* pWndMsg, void* pWMMParam );
	static void CaretObjPosChangingCallback( const PosObjBase* pCaretPosOld, const PosObjBase* pCaretPosNew, void* pCOCCParam );
	static void HMEditorWndMsg2SBWndMsg( const HMEditorWndMsg* pEditorWndMsg, HMSBWndMsg* pSBWndMsg );
	static void HMSBWndMsg2EditorWndMsg( const HMSBWndMsg* pSBWndMsg, HMEditorWndMsg* pEditorWndMsg );

private:
	HMEditor* m_pEditor;
	HMScrollBar* m_pScrollBarV;
	unsigned int m_idCSCC;
	unsigned int m_idSPCC;
	unsigned int m_idSBLBDC;
	unsigned int m_idWMM;
	unsigned int m_idCOCC;
	unsigned int m_idVLTOCC;
	unsigned int m_uFlag;
	PosObjBase* m_pCaretPosLast;
	unsigned int m_uWheelScrollLines;
};



#endif //__HMEDITORSCROLLABLE_H__