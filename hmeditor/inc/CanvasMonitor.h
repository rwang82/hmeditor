#ifndef __CANVASMONITOR_H__
#define __CANVASMONITOR_H__
#include "PatternObserver.h"
#include "HMEditorDefs.h"
#include <map>
//
class HMEditorRoot;
//
typedef void HMEDITOR_API (*fnCanvasSizeChangeCallbackType)( void* pCSCCParam );
#define CSCCID_INVALID (0)
//
typedef void HMEDITOR_API (*fnViewLTOriginChangeCallbackType)( void* pCSCCParam );
#define VLTOCCID_INVALID (0)
//
class CanvasMonitor : public HMObserver{
	struct CSCCItem {
		fnCanvasSizeChangeCallbackType m_pfnCSCCProc;
		void* m_pCSCCParam;
	};
	typedef unsigned int cscc_id_type;
	typedef std::map< cscc_id_type, CSCCItem* > csccid2item_map_type;
	//
	struct VLTOCCItem {
		fnViewLTOriginChangeCallbackType m_pfnVLTOCCProc;
		void* m_pVLTOCCParam;
	};
	typedef unsigned int vltocc_id_type;
	typedef std::map< vltocc_id_type, VLTOCCItem* > vltoccid2item_map_type;

public:
	CanvasMonitor( HMEditorRoot* pEditorRoot );
	virtual ~CanvasMonitor();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

public:
	cscc_id_type RegCSCCItem( fnCanvasSizeChangeCallbackType pfnCSCCProc, void* pCSCCParam );
	void UnRegCSCCItem( cscc_id_type idCSCC );
	//
	vltocc_id_type RegVLTOCCItem( fnViewLTOriginChangeCallbackType pfnVLTOCCProc, void* pVLTOCCParam );
	void UnRegVLTOCCItem( vltocc_id_type idVLTOCC );


private:
	void _On_HMEDITORCANVAS_EVENT_CANVASSIZE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );
	void _On_HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	BOOL _HasCSCCItem( cscc_id_type idCSSS );
	void _ClearAllCSCCItem();
	void _NotifyCanvasSizeChange();
	//
	BOOL _HasVLTOCCItem( vltocc_id_type idVLTOCC );
	void _ClearAllVLTOCCItem();
	void _NotifyViewLTOriginChange();

private:
	HMEditorRoot* m_pEditorRoot;
	cscc_id_type m_uCSCCIdBase;
	csccid2item_map_type m_mapCSCCId2Item;
	vltocc_id_type m_uVLTOCCIdBase;
	vltoccid2item_map_type m_mapVLTOCCId2Item;
};

#endif //__CANVASMONITOR_H__