#ifndef __CARETMONITOR_H__
#define __CARETMONITOR_H__
#include "PatternObserver.h"
#include "HMEditorDefs.h"
#include <map>
//
class CaretObjBase;
class PosObjBase;
//
typedef void HMEDITOR_API (*fnCaretObjChangingCallbackType)( const PosObjBase* pCaretPosOld, const PosObjBase* pCaretPosNew, void* pCOCCParam );
#define COCCID_INVALID (0)
//
class CaretMonitor : public HMObserver{
	struct COCCItem {
		fnCaretObjChangingCallbackType m_pfnCOCCProc;
		void* m_pCOCCParam;
	};
	typedef unsigned int cocc_id_type;
	typedef std::map< cocc_id_type, COCCItem* > coccid2item_map_type;
public:
	CaretMonitor();
	virtual ~CaretMonitor();

	// interface of HMObserver
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

public:
	cocc_id_type RegCOCCItem( fnCaretObjChangingCallbackType pfnCOCCProc, void* pCOCCParam );
	void UnRegCOCCItem( cocc_id_type idCOCC );

private:
	void _On_HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue );

private:
	BOOL _HasCOCCItem( cocc_id_type idCOCC ) const;
	void _ClearAllCOCCItem();
	void _NotifyCaretObjChanging( CaretObjBase* pCaretObjOld, CaretObjBase* pCaretObjNew );
	
private:
	coccid2item_map_type m_mapCOCCId2Item;
	cocc_id_type m_idCOCCBase;
};

#endif //__CARETMONITOR_H__