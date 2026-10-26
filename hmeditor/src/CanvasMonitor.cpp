#include "stdafx.h"
#include "HMEditorRoot.h"
#include "HMEditorView.h"
#include "HMEditorCanvas.h"
#include "CanvasMonitor.h"
#include "HMEditorEventDefs.h"
#include <assert.h>
//vltocc_id_type m_uVLTOCCIdBase;
//vltoccid2item_map_type m_mapVLTOCCId2Item;
CanvasMonitor::CanvasMonitor( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot )
, m_uCSCCIdBase( CSCCID_INVALID )
, m_uVLTOCCIdBase( VLTOCCID_INVALID ) {
}

CanvasMonitor::~CanvasMonitor() {
	_ClearAllCSCCItem();
	_ClearAllVLTOCCItem();
}

void CanvasMonitor::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORCANVAS_EVENT_CANVASSIZE:
		{
			_On_HMEDITORCANVAS_EVENT_CANVASSIZE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS:
		{
			_On_HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void CanvasMonitor::_On_HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORCANVAS_EVENT_SETVIEWLTORIGININCANVAS ) {
		assert( FALSE );
		return;
	}

	// notify
	_NotifyViewLTOriginChange();
}

void CanvasMonitor::_On_HMEDITORCANVAS_EVENT_CANVASSIZE( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORCANVAS_EVENT_CANVASSIZE ) {
		assert( FALSE );
		return;
	}
	
	// notify
	_NotifyCanvasSizeChange();
}

void CanvasMonitor::_ClearAllCSCCItem() {
	csccid2item_map_type::iterator itId2Item, iendId2Item;
	CSCCItem* pCSCCItem = NULL;

	iendId2Item = m_mapCSCCId2Item.end();
	for ( itId2Item = m_mapCSCCId2Item.begin(); itId2Item!=iendId2Item; ++itId2Item ) {
		pCSCCItem = itId2Item->second;
		if ( pCSCCItem ) {
			delete pCSCCItem;
			pCSCCItem = NULL;
		}
	}
	m_mapCSCCId2Item.clear();
}

CanvasMonitor::cscc_id_type CanvasMonitor::RegCSCCItem( fnCanvasSizeChangeCallbackType pfnCSCCProc, void* pCSCCParam ) {
	if ( !pfnCSCCProc )
		return CSCCID_INVALID;
	cscc_id_type newCSCCId;
	CSCCItem* pCSCCItemNew = NULL;

	newCSCCId = ( ++m_uCSCCIdBase );
	pCSCCItemNew = new CSCCItem;
	pCSCCItemNew->m_pfnCSCCProc = pfnCSCCProc;
	pCSCCItemNew->m_pCSCCParam = pCSCCParam;
	assert( !_HasCSCCItem( newCSCCId ) );
	m_mapCSCCId2Item[ newCSCCId ] = pCSCCItemNew;

	return newCSCCId;
}

void CanvasMonitor::UnRegCSCCItem( cscc_id_type idCSCC ) {
	csccid2item_map_type::iterator itId2Item;
	CSCCItem* pCSCCItem = NULL;

	itId2Item = m_mapCSCCId2Item.find( idCSCC );
	if ( itId2Item == m_mapCSCCId2Item.end() )
		return;
	pCSCCItem = itId2Item->second;
	assert( pCSCCItem );
	delete pCSCCItem;
	pCSCCItem = NULL;
	m_mapCSCCId2Item.erase( itId2Item );
}

BOOL CanvasMonitor::_HasCSCCItem( cscc_id_type idCSSS ) {
	return ( m_mapCSCCId2Item.find( idCSSS ) != m_mapCSCCId2Item.end() );
}


void CanvasMonitor::_NotifyCanvasSizeChange() {
	csccid2item_map_type::iterator itId2Item, iendId2Item;
	CSCCItem* pCSCCItem = NULL;

	iendId2Item = m_mapCSCCId2Item.end();
	for ( itId2Item = m_mapCSCCId2Item.begin(); itId2Item!=iendId2Item; ++itId2Item ) {
		pCSCCItem = itId2Item->second;
		if ( pCSCCItem ) {
			pCSCCItem->m_pfnCSCCProc( pCSCCItem->m_pCSCCParam );
		}
	}
}

CanvasMonitor::vltocc_id_type CanvasMonitor::RegVLTOCCItem( fnViewLTOriginChangeCallbackType pfnVLTOCCProc, void* pVLTOCCParam ) {
	if ( !pfnVLTOCCProc )
		return VLTOCCID_INVALID;
	vltocc_id_type newVLTOCCId;
	VLTOCCItem* pVLTOCCItem = NULL;
	
	newVLTOCCId = ( ++m_uVLTOCCIdBase );
	assert( !_HasVLTOCCItem( newVLTOCCId ) );
	pVLTOCCItem = new VLTOCCItem;
	pVLTOCCItem->m_pfnVLTOCCProc = pfnVLTOCCProc;
	pVLTOCCItem->m_pVLTOCCParam = pVLTOCCParam;
	m_mapVLTOCCId2Item[ newVLTOCCId ] = pVLTOCCItem;

	return newVLTOCCId;
}

void CanvasMonitor::UnRegVLTOCCItem( vltocc_id_type idVLTOCC ) {
	vltoccid2item_map_type::iterator itId2Item;
	VLTOCCItem* pVLTOCCItem = NULL;

	itId2Item = m_mapVLTOCCId2Item.find( idVLTOCC );
	if ( itId2Item == m_mapVLTOCCId2Item.end() )
		return;
	pVLTOCCItem = itId2Item->second;
	if ( pVLTOCCItem )
		delete pVLTOCCItem;
	pVLTOCCItem = NULL;
	m_mapVLTOCCId2Item.erase( itId2Item );
}

BOOL CanvasMonitor::_HasVLTOCCItem( vltocc_id_type idVLTOCC ) {
	return ( m_mapVLTOCCId2Item.find( idVLTOCC ) != m_mapVLTOCCId2Item.end() );
}

void CanvasMonitor::_ClearAllVLTOCCItem() {
	vltoccid2item_map_type::iterator itId2Item, iendId2Item;
	VLTOCCItem* pVLTOCCItem = NULL;

	iendId2Item = m_mapVLTOCCId2Item.end();
	for ( itId2Item = m_mapVLTOCCId2Item.begin(); itId2Item!=iendId2Item; ++itId2Item ) {
		pVLTOCCItem = itId2Item->second;
		if ( !pVLTOCCItem ) {
			assert( FALSE );
			continue;
		}
		delete pVLTOCCItem;
	}
	m_mapVLTOCCId2Item.clear();
}

void CanvasMonitor::_NotifyViewLTOriginChange() {
	vltoccid2item_map_type::iterator itId2Item, iendId2Item;
	VLTOCCItem* pVLTOCCItem = NULL;

	iendId2Item = m_mapVLTOCCId2Item.end();
	for ( itId2Item = m_mapVLTOCCId2Item.begin(); itId2Item!=iendId2Item; ++itId2Item ) {
		pVLTOCCItem = itId2Item->second;
		if ( !pVLTOCCItem ) {
			assert( FALSE );
			continue;
		}
		pVLTOCCItem->m_pfnVLTOCCProc( pVLTOCCItem->m_pVLTOCCParam );
	}
}