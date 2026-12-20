#include "stdafx.h"
#include "HMEditorWMPClipboard.h"
#include "HMEditorRoot.h"
#include "HMEditorEventDefs.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorPickEngine.h"
#include "HMEditorController.h"
#include "HMEditorMisc.h"
#include "HMEditorCharConv.h"
#include "HMEditorFocusHive.h"
#include "DataExportJson.h"
#include "CmdDeletePickedObjs.h"
#include "CaretObjBase.h"
#include "FontDepository.h"
#include "PositionObj.h"
#include "HMEditorCharConv.h"
#include "funcpack.h"
#include "memfuncpack.h"
#include <assert.h>
#include "Json/json.h"

//
#define KEYDOWN_FLAG (0x8000)
//
HMEditorWMPClipBoard::HMEditorWMPClipBoard( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ) {
	
}

HMEditorWMPClipBoard::~HMEditorWMPClipBoard() {

}

void HMEditorWMPClipBoard::Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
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

void HMEditorWMPClipBoard::_On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORWNDMSGSINK_EVENT_MSG ) {
		assert( FALSE );
		return;
	}
	HMEditorWndMsg* pWndMsg = NULL;

	pWndMsg = ( HMEditorWndMsg* )pEventParam;
	if ( !pWndMsg ) {
		assert( FALSE );
		return;
	}
	//
	switch ( pWndMsg->m_message )
	{
	case WM_KEYDOWN:
		{
			_On_WM_KEYDOWN( pWndMsg );
		}
		break;
	case WM_CHAR:
		{
			
		}
		break;
	default:
		break;
	}
}

void HMEditorWMPClipBoard::_On_WM_KEYDOWN( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || ( pWndMsg->m_message != WM_KEYDOWN ) ) {
		assert( FALSE );
		return;
	}
	if ( !FOCUSHIVE_INSTANCE->IsIAmHere( EFOCUSTYPE_KEYBOARD, m_pEditorRoot ) ) {
		return; // i'm not the focus of keyboard.
	}

	switch ( pWndMsg->m_wParam )
	{
	case 'C':
		{
			_On_KEYDOWN_C( pWndMsg );
		}
		break;
	case 'V':
		{
			_On_KEYDOWN_V( pWndMsg );
		}
		break;
	case 'X':
		{
			_On_KEYDOWN_X( pWndMsg );
		}
		break;
	default:
		break;
	}
}


void HMEditorWMPClipBoard::_On_KEYDOWN_X( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || (pWndMsg->m_message != WM_KEYDOWN) || (pWndMsg->m_wParam != 'X') ) {
		assert( FALSE );
		return;
	}
	BOOL bCtrlDown = FALSE;

	SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		bCtrlDown = TRUE;
	}
	if ( !bCtrlDown ) 
		return;
	pWndMsg->m_bEatWndMsg = TRUE;

	HMEditorDoCut( m_pEditorRoot );
}

void HMEditorWMPClipBoard::_On_KEYDOWN_C( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || (pWndMsg->m_message != WM_KEYDOWN) || (pWndMsg->m_wParam != 'C') ) {
		assert( FALSE );
		return;
	}
	BOOL bCtrlDown = FALSE;

	SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		bCtrlDown = TRUE;
	}
	if ( !bCtrlDown ) 
		return;
	pWndMsg->m_bEatWndMsg = TRUE;

	HMEditorDoCopy( m_pEditorRoot );
}

void HMEditorWMPClipBoard::_On_KEYDOWN_V( HMEditorWndMsg* pWndMsg ) {
	if ( !pWndMsg || (pWndMsg->m_message != WM_KEYDOWN) || (pWndMsg->m_wParam != 'V') ) {
		assert( FALSE );
		return;
	}
	BOOL bCtrlDown = FALSE;

	SHORT sKeyState = GetAsyncKeyStateOverride(VK_CONTROL );
	if ( ( sKeyState & KEYDOWN_FLAG ) == KEYDOWN_FLAG ) {
		bCtrlDown = TRUE;
	}
	if ( !bCtrlDown ) 
		return;

	pWndMsg->m_bEatWndMsg = TRUE;

	HMEditorDoPaste( m_pEditorRoot );
}

BOOL HMEditorWMPClipBoard::DelStuffObjsPicked() {
	CaretObjBase* pCurCaretObj = NULL;
	BOOL bRet = FALSE;
	//
	if ( m_pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_INIT )
		return TRUE; //no stuff object have been picked.
	bRet = m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( m_pEditorRoot );
	//
	return bRet;
}

unsigned int HMEditorWMPClipBoard::GetDataCountFromDataExport( const Json::Value& valRootDataExportJson ) {
	const Json::Value& aryDatas = valRootDataExportJson[ DATAEXPORTJSON_SECTION_DATAS ];

	return aryDatas.size();
}
