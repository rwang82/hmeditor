#include "stdafx.h"
#include "EditorWndMsgHook.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include <assert.h>

EditorWndMsgHook::EditorWndMsgHook()
: m_idWMMBase( WMMID_INVALID ) {

}

EditorWndMsgHook::~EditorWndMsgHook() {
	_ClearAllWMMItem();
}

void EditorWndMsgHook::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORWNDMSGSINK_EVENT_MSG:
		{
			_On_HMEDITORWNDMSGSINK_EVENT_MSG( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}

void EditorWndMsgHook::_NotifyWndMsg( HMEditorWndMsg* pEditorWndMsg ) {
	if ( !pEditorWndMsg )
		return;
	wmmid2item_map_type::iterator itWMMId2Item, iendWMMId2Item;
	WMMItem* pWMMItem = NULL;

	iendWMMId2Item = m_mapWMMId2Item.end();
	for ( itWMMId2Item = m_mapWMMId2Item.begin(); itWMMId2Item!=iendWMMId2Item; ++itWMMId2Item ) {
		pWMMItem = itWMMId2Item->second;
		if ( !pWMMItem )
			continue;
		pWMMItem->m_fnWMMProc( pEditorWndMsg, pWMMItem->m_pWMMParam );
	}
}

void EditorWndMsgHook::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	HMEditorWndMsg* pWndMsg = (HMEditorWndMsg*)pEventParam;
	if ( !pWndMsg ) return;
	
	_NotifyWndMsg( pWndMsg );
}

EditorWndMsgHook::wmm_id_type EditorWndMsgHook::RegWMMItem( pfnWndMsgMonitorType pfnWndMsgMonitor, void* pWMMParam ) {
	if ( !pfnWndMsgMonitor ) 
		return WMMID_INVALID;
	wmm_id_type newWMMId;
	WMMItem* pWMMItem = NULL;

	newWMMId = (++m_idWMMBase);
	pWMMItem = new WMMItem;
	pWMMItem->m_fnWMMProc = pfnWndMsgMonitor;
	pWMMItem->m_pWMMParam = pWMMParam;
	assert( !_HasRegWMMItem( newWMMId ) );
	m_mapWMMId2Item[ newWMMId ] = pWMMItem;

	return newWMMId;
}

void EditorWndMsgHook::UnRegWMMItem( wmm_id_type idWMM ) {
	wmmid2item_map_type::iterator itWMMId2Item, iendWMMId2Item;
	WMMItem* pWMMItem = NULL;

	itWMMId2Item = m_mapWMMId2Item.find( idWMM );
	if ( itWMMId2Item == m_mapWMMId2Item.end() ) 
		return;

	pWMMItem = itWMMId2Item->second;
	if ( pWMMItem ) {
		delete pWMMItem;
		pWMMItem = NULL;
	}
	m_mapWMMId2Item.erase( itWMMId2Item );
}

BOOL EditorWndMsgHook::_HasRegWMMItem( wmm_id_type idWMM ) {
	if ( m_mapWMMId2Item.size() == 0 )
		return FALSE;
	wmmid2item_map_type::iterator itWMMId2Item;

	itWMMId2Item = m_mapWMMId2Item.find( idWMM );
	return itWMMId2Item != m_mapWMMId2Item.end();
}

void EditorWndMsgHook::_ClearAllWMMItem() {
	wmmid2item_map_type::iterator itWMMId2Item, iendWMMId2Item;
	WMMItem* pWMMItem = NULL;

	iendWMMId2Item = m_mapWMMId2Item.end();
	for ( itWMMId2Item = m_mapWMMId2Item.begin(); itWMMId2Item!=iendWMMId2Item; ++itWMMId2Item ) {
		pWMMItem = itWMMId2Item->second;
		if ( pWMMItem ) {
			delete pWMMItem;
			pWMMItem = NULL;
		}
	}
	m_mapWMMId2Item.clear();
}

