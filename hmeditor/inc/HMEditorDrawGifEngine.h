#ifndef __HMEDITORDRAWGIFENGINE_H__
#define __HMEDITORDRAWGIFENGINE_H__
#include "PatternObserver.h"
#include <map>
#include <deque>
//
class HMEditorRoot;
class PicGifObject;
class CStuffObjPicGif;
class StuffObjBase;
struct HMEditorWndMsg;
//
class HMEditorDrawGifEngine : public HMObserver{
	typedef std::deque< CStuffObjPicGif* > gifstuffobj_container_type;
	struct GifObjInfo 
	{
		typedef std::deque< unsigned int > framedelay_container_type;
		GifObjInfo( unsigned int uPicGifId );
		~GifObjInfo();
		unsigned int m_uCurFrameIndex;
		unsigned int m_uFrameCount;
		DWORD m_dwCurFrameTime;
		gifstuffobj_container_type m_containerGifStuffObj;
		framedelay_container_type m_containerFrameDelay;
	};
	typedef std::map< unsigned int, GifObjInfo* > gifpicid2info_map_type;
	typedef std::deque< unsigned int > gifpicid_container_type;
	typedef std::deque< gifpicid_container_type* > needdraw_container_type;
	typedef std::deque< unsigned int > stuffobjid_container_type;
	typedef std::deque< StuffObjBase* > stuffobj_container_type;

public:
	HMEditorDrawGifEngine( HMEditorRoot* pEditorRoot );
	virtual ~HMEditorDrawGifEngine();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	
private:
	void _OnHMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_INSERT_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _OnHMEDITORVIEW_EVENT_ATTACHWINDOW( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	void _On_WM_HMEDITOR_DRAWGIFTRIGGER( HMEditorWndMsg* pWndMsg );

private:
	BOOL _AddStuffObjPicGif( CStuffObjPicGif* pStuffObjPicGif );
	BOOL _RemoveStuffObjPicGif( CStuffObjPicGif* pStuffObjPicGif );
	void _ClearAllGifInfo();
	BOOL _SafeEnterFunc();
	void _SafeExitFunc();
	void _CheckIsNeedStartTriggerThread();
	void _CheckIsNeedStopTriggerThread();
	BOOL _QueryPicGifNeedDraw( DWORD dwCurTime, gifpicid_container_type* pContainerPicGifNeedDraw );
	BOOL _PushBackNeedDraw( gifpicid_container_type* pContainerPicGifNeedDraw );
	BOOL _PopFrontNeedDraw( gifpicid_container_type** ppContainerPicGifNeedDraw );
	unsigned int _GetNeedDrawCount();
	void _ClearNeedDraw();
	BOOL _FilterGifObjId( const stuffobjid_container_type& containerIdSrc, stuffobjid_container_type& containerStuffObjIdGifType );
	BOOL _FilterGifObj( const stuffobj_container_type& containerStuffObjSrc, stuffobj_container_type& containerStuffObjGifType );
	
private:
	static DWORD WINAPI DrawGifTriggerThreadProc( LPVOID lpParameter );
	
private:
	HMEditorRoot* m_pEditorRoot;
	gifpicid2info_map_type m_mapGifPicId2Info;
	HANDLE m_hEventAccessSafe;
	HANDLE m_hEventCancelAccess;
	HANDLE m_hEventExitTriggerThread;
	HANDLE m_hThreadDrawGifTrigger;
	unsigned int m_uFlag;
	unsigned int m_uTriggerDelayMS;
	needdraw_container_type m_containerNeedDraw;
	HANDLE m_hEventAccessNeedDrawContainer;
	HWND hWndDrawGif;
};



#endif //__HMEDITORDRAWGIFENGINE_H__