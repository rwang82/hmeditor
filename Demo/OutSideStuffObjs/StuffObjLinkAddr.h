#ifndef __STUFFOBJLINKADDR_H__
#define __STUFFOBJLINKADDR_H__
#include "../StuffObjs/StuffObjTxtSeg.h"
#include "../DemoDefs.h"
#include <string>
#include "tchar.h"
//
class HMEditorCanvas;
//
class CStuffObjLinkAddr : public CStuffObjTxtSeg {
public:
	typedef std::basic_string< TCHAR > string_type;
public:
	CStuffObjLinkAddr( const string_type& strLinkAddr, unsigned int uFontId, HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale = ZOOMSCALE_RAW );
	virtual ~CStuffObjLinkAddr();

public:
	virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE );
	virtual unsigned int GetType() const { return STUFFOBJTYPE_LINKADDR; }
	virtual BOOL IsSupportClickPick() { return TRUE; }

protected:
	virtual CaretObjBase* _CreateCaretObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	virtual PosObjBase* _CreatePosObj( unsigned int uLineNum, unsigned int xPosHitInCanvas, HMEditorRoot* pEditorRoot );
	virtual void _OnWndMsg( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot );
	virtual HCURSOR _GetHCursor();

private:
	void _On_WM_LBUTTONDOWN( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot );
	void _On_WM_LBUTTONDBLCLK( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot );
	void _On_WM_LBUTTONUP( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot );
	void _On_WM_MOUSEMOVE( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot );
	
private:
	void _CancelLBtnDownFlag();
	void _SetLBtnDownFlag();
	BOOL _IsLBtnDown();
	void _CancelMouseMoveInFlag();
	void _SetMouseMoveInFlag();
	BOOL _IsMouseMoveIn();

private:
	unsigned int m_uFlag;
}; 


#endif //__STUFFOBJLINKADDR_H__