#include "stdafx.h"
#include "CaretMonitor.h"
#include "HMEditorEventDefs.h"
#include "CaretObjBase.h"
#include <assert.h>

CaretMonitor::CaretMonitor()
: m_idCOCCBase( COCCID_INVALID ) {

}

CaretMonitor::~CaretMonitor() {
	_ClearAllCOCCItem();
}

void CaretMonitor::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING:
		{
			_On_HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void CaretMonitor::_On_HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORCARETENGINE_EVENT_CARETOBJ_CHANGING ) {
		assert( FALSE );
		return;
	}
	CaretObjBase* pCaretObjOld = (CaretObjBase*)pEventParam;
	CaretObjBase* pCaretObjNew = (CaretObjBase*)pEventParam2;
	
	_NotifyCaretObjChanging( pCaretObjOld, pCaretObjNew );
}

void CaretMonitor::_NotifyCaretObjChanging( CaretObjBase* pCaretObjOld, CaretObjBase* pCaretObjNew ) {
	coccid2item_map_type::iterator itId2Item, iendId2Item;
	COCCItem* pCOCCItem = NULL;
	PosObjBase* pCaretPosOld = NULL;
	PosObjBase* pCaretPosNew = NULL;

	//
	if ( pCaretObjOld ) {
		pCaretPosOld = pCaretObjOld->CreatePosObj();
	}
	if ( pCaretObjNew ) {
		pCaretPosNew = pCaretObjNew->CreatePosObj();
	}

	//
	iendId2Item = m_mapCOCCId2Item.end();
	for ( itId2Item = m_mapCOCCId2Item.begin(); itId2Item!=iendId2Item; ++itId2Item ) {
		pCOCCItem = itId2Item->second;
		pCOCCItem->m_pfnCOCCProc( pCaretPosOld, pCaretPosNew, pCOCCItem->m_pCOCCParam );
	}

	//
	if ( pCaretPosOld )
		delete pCaretPosOld;
	pCaretPosOld = NULL;
	if ( pCaretPosNew )
		delete pCaretPosNew;
	pCaretPosNew = NULL;
}

CaretMonitor::cocc_id_type CaretMonitor::RegCOCCItem( fnCaretObjChangingCallbackType pfnCOCCProc, void* pCOCCParam ) {
	if ( !pfnCOCCProc ) 
		return COCCID_INVALID;
	cocc_id_type newCOCCId;
	COCCItem* pCOCCItem = NULL;
	
	newCOCCId = (++m_idCOCCBase);
	assert( !_HasCOCCItem( newCOCCId ) );
	pCOCCItem = new COCCItem;
	pCOCCItem->m_pfnCOCCProc = pfnCOCCProc;
	pCOCCItem->m_pCOCCParam = pCOCCParam;
	m_mapCOCCId2Item[ newCOCCId ] = pCOCCItem;
	return newCOCCId;
}  

void CaretMonitor::UnRegCOCCItem( cocc_id_type idCOCC ) {
	coccid2item_map_type::iterator itId2Item;
	COCCItem* pCOCCItem = NULL;
	
	itId2Item = m_mapCOCCId2Item.find( idCOCC );
	if ( itId2Item == m_mapCOCCId2Item.end() )
		return; //
	pCOCCItem = itId2Item->second;
	delete pCOCCItem;
	pCOCCItem = NULL;
	m_mapCOCCId2Item.erase( itId2Item );
}

BOOL CaretMonitor::_HasCOCCItem( cocc_id_type idCOCC ) const {
	if ( m_mapCOCCId2Item.size() == 0 ) return FALSE;
	coccid2item_map_type::const_iterator c_itId2Item;

	c_itId2Item = m_mapCOCCId2Item.find( idCOCC );
	return c_itId2Item!=m_mapCOCCId2Item.end();
}

void CaretMonitor::_ClearAllCOCCItem() {
	coccid2item_map_type::iterator itId2Item, iendId2Item;
	COCCItem* pCOCCItem = NULL;

	iendId2Item = m_mapCOCCId2Item.end();
	for ( itId2Item = m_mapCOCCId2Item.begin(); itId2Item!=iendId2Item; ++itId2Item ) {
		pCOCCItem = itId2Item->second;
		if ( pCOCCItem )
			delete pCOCCItem;
		pCOCCItem = NULL;
	}
	m_mapCOCCId2Item.clear();
}
