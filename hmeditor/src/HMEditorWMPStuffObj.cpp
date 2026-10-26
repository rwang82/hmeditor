#include "stdafx.h"
#include "HMEditorWMPStuffObj.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorCanvas.h"
#include "HMEditorView.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include <assert.h>
//
HMEditorWMPStuffObj::HMEditorWMPStuffObj( HMEditorRoot* pEditorRoot ) 
: m_pEditorRoot( pEditorRoot )
, m_pStuffObjLBtnDownHit( NULL ) {

}

HMEditorWMPStuffObj::~HMEditorWMPStuffObj() {

}

void HMEditorWMPStuffObj::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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

void HMEditorWMPStuffObj::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	HMEditorWndMsg* pWndMsg = NULL;
	HMEditorData::stuffobj_container_type containerStuffObj;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	
	pWndMsg = ( HMEditorWndMsg* )pEventParam;
	if ( !pWndMsg ) {
		assert( FALSE );
		return;
	}
	
	containerStuffObj.clear();
	m_pEditorRoot->m_pEditorData->GetAllStuffObj( containerStuffObj );
	//
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		(*itStuffObj)->_OnWndMsg( pWndMsg, m_pEditorRoot );
		if ( pWndMsg->m_bEatWndMsg )
			break;
	}
	
}
