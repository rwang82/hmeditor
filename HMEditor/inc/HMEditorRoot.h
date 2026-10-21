#ifndef __HMEDITORROOT_H__
#define __HMEDITORROOT_H__

//
class HMEditorView;
class HMEditorData;
class HMEditorController;
class HMEditorWndMsgSink;
class HMEditorLayoutEngine;
class HMEditorCaretEngine;
class HMEditorDrawStuffObjTrigger;
class HMEditorDrawGifEngine;
class HMEditorPickEngine;
class HMEditorCfgParam;
class HMEditorViewOriginEngine;
class HMEditorFocusEngine;
class HMEditorWMPCaretObj;
class HMEditorWMPKeyboardInput;
class HMEditorWMPCmd;
class HMEditorWMPMisc;
class HMEditorWMPStuffObj;
class HMEditorWMPCursor;
class HMEditorWMPZoomScale;
class HMEditorWMPClipBoard;
class HMEditorWMPIME;
class HMEditorRoot {
public:
	HMEditorRoot();
	~HMEditorRoot();

private:
	void _Initial();

public:
	HMEditorData* m_pEditorData;
	HMEditorView* m_pEditorView;
	HMEditorController* m_pEditorController;
	HMEditorWndMsgSink* m_pEditorWndMsgSink;
	HMEditorLayoutEngine* m_pEditorLayoutEngine;
	HMEditorCaretEngine* m_pEditorCaretEngine;
	HMEditorDrawStuffObjTrigger* m_pEditorDrawStuffObjTrigger;
	HMEditorPickEngine* m_pEditorPickEngine;
	HMEditorCfgParam* m_pEditorCfgParam;
	HMEditorDrawGifEngine* m_pEditorDrawGifEngine;
	HMEditorViewOriginEngine* m_pEditorViewOriginEngine;
	HMEditorFocusEngine* m_pEditorFocusEngine;
	HMEditorWMPCaretObj* m_pEditorWMPCaretObj;
	HMEditorWMPKeyboardInput* m_pEditorWMPKeyboardInput;
	HMEditorWMPCmd* m_pEditorWMPCmd;
	HMEditorWMPMisc* m_pEditorWMPMisc;
	HMEditorWMPStuffObj* m_pEditorWMPStuffObj;
	HMEditorWMPCursor* m_pEditorWMPCursor;
	HMEditorWMPZoomScale* m_pEditorWMPZoomScale;
	HMEditorWMPClipBoard* m_pEditorWMPClipBoard;
	HMEditorWMPIME* m_pEditorWMPIME;
};



#endif //__HMEDITORROOT_H__