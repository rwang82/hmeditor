#include "stdafx.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorController.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorDrawStuffObjTrigger.h"
#include "HMEditorDrawGifEngine.h"
#include "HMEditorPickEngine.h"
#include "HMEditorViewOriginEngine.h"
#include "HMEditorFocusEngine.h"
#include "HMEditorFocusHive.h"
#include "HMEditorWMPCaretObj.h"
#include "HMEditorWMPKeyboardInput.h"
#include "HMEditorWMPCmd.h"
#include "HMEditorWMPMisc.h"
#include "HMEditorWMPStuffObj.h"
#include "HMEditorWMPCursor.h"
#include "HMEditorWMPZoomScale.h"
#include "HMEditorWMPClipboard.h"
#include "HMEditorWMPIME.h"
#include "HMEditorCfgParam.h"
#include "HMPhyCaret.h"

HMEditorRoot::HMEditorRoot()
: m_pEditorData( new HMEditorData() )
, m_pEditorView( new HMEditorView() )
, m_pEditorController( new HMEditorController() )
, m_pEditorWndMsgSink( new HMEditorWndMsgSink( this ) )
, m_pEditorLayoutEngine( new HMEditorLayoutEngine( this ) )
, m_pEditorCaretEngine( new HMEditorCaretEngine( this ) )
, m_pEditorDrawStuffObjTrigger( new HMEditorDrawStuffObjTrigger( this ) )
, m_pEditorPickEngine( new HMEditorPickEngine( this ) )
, m_pEditorCfgParam( new HMEditorCfgParam() )
, m_pEditorDrawGifEngine( new HMEditorDrawGifEngine( this ) )
, m_pEditorViewOriginEngine( new HMEditorViewOriginEngine( this ) )
, m_pEditorFocusEngine( new HMEditorFocusEngine( this ) )
, m_pEditorWMPCaretObj( new HMEditorWMPCaretObj( this ) )
, m_pEditorWMPKeyboardInput( new HMEditorWMPKeyboardInput( this ) )
, m_pEditorWMPCmd( new HMEditorWMPCmd( this ) )
, m_pEditorWMPMisc( new HMEditorWMPMisc( this ) )
, m_pEditorWMPStuffObj( new HMEditorWMPStuffObj( this ) )
, m_pEditorWMPCursor( new HMEditorWMPCursor( this ) )
, m_pEditorWMPZoomScale( new HMEditorWMPZoomScale( this ) )
, m_pEditorWMPClipBoard( new HMEditorWMPClipBoard( this ) )
, m_pEditorWMPIME( new HMEditorWMPIME( this ) )
{
	//
	_Initial();	
}

HMEditorRoot::~HMEditorRoot() {

	FOCUSHIVE_INSTANCE->LetMeOut( this );

	// sever all observer links first: components below fire events on destruction
	// (e.g. HMEditorData fires ERASING on _DeleteAllStuffObj), and nobody
	// unregisters in destructors - without this, subjects broadcast into
	// already-deleted observers (dangling dispatch).
	m_pEditorData->EraseAllRegister();
	m_pEditorWndMsgSink->EraseAllRegister();
	m_pEditorView->EraseAllRegister();
	m_pEditorView->GetCanvas()->EraseAllRegister();
	m_pEditorPickEngine->EraseAllRegister();
	m_pEditorCaretEngine->EraseAllRegister();
	m_pEditorCfgParam->EraseAllRegister();

	if ( m_pEditorWMPIME ) {
		delete m_pEditorWMPIME;
		m_pEditorWMPIME = NULL;
	}

	if ( m_pEditorWMPClipBoard ) {
		delete m_pEditorWMPClipBoard;
		m_pEditorWMPClipBoard = NULL;
	}

	if ( m_pEditorWMPZoomScale ) {
		delete m_pEditorWMPZoomScale;
		m_pEditorWMPZoomScale = NULL;
	}

	if ( m_pEditorWMPCursor ) {
		delete m_pEditorWMPCursor;
		m_pEditorWMPCursor = NULL;
	}

	if ( m_pEditorWMPStuffObj ) {
		delete m_pEditorWMPStuffObj;
		m_pEditorWMPStuffObj = NULL;
	}

	if ( m_pEditorWMPMisc ) {
		delete m_pEditorWMPMisc;
		m_pEditorWMPMisc = NULL;
	}

	if ( m_pEditorWMPCmd ) {
		delete m_pEditorWMPCmd;
		m_pEditorWMPCmd = NULL;
	}

	if ( m_pEditorWMPKeyboardInput ) {
		delete m_pEditorWMPKeyboardInput;
		m_pEditorWMPKeyboardInput = NULL;
	}

	if ( m_pEditorWMPCaretObj ) {
		delete m_pEditorWMPCaretObj;
		m_pEditorWMPCaretObj = NULL;
	}

	if ( m_pEditorFocusEngine ) {
		delete m_pEditorFocusEngine;
		m_pEditorFocusEngine = NULL;
	}

	if ( m_pEditorViewOriginEngine ) {
		delete m_pEditorViewOriginEngine;
		m_pEditorViewOriginEngine = NULL;
	}

	if ( m_pEditorPickEngine ) {
		delete m_pEditorPickEngine;
		m_pEditorPickEngine = NULL;
	}

	if ( m_pEditorDrawGifEngine ) {
		delete m_pEditorDrawGifEngine;
		m_pEditorDrawGifEngine = NULL;
	}
	if ( m_pEditorDrawStuffObjTrigger ) {
		delete m_pEditorDrawStuffObjTrigger;
		m_pEditorDrawStuffObjTrigger = NULL;
	}

	if ( m_pEditorCaretEngine ) {
		delete m_pEditorCaretEngine;
		m_pEditorCaretEngine = NULL;
	}
	if ( m_pEditorLayoutEngine ) {
		delete m_pEditorLayoutEngine;
		m_pEditorLayoutEngine = NULL;
	}
	if ( m_pEditorWndMsgSink ) {
		delete m_pEditorWndMsgSink;
		m_pEditorWndMsgSink = NULL;
	}
	if ( m_pEditorData ) {
		delete m_pEditorData;
		m_pEditorData = NULL;
	}
	if ( m_pEditorView ) {
		delete m_pEditorView;
		m_pEditorView = NULL;
	}
	if ( m_pEditorController ) {
		delete m_pEditorController;
		m_pEditorController = NULL;
	}
	if ( m_pEditorCfgParam ) {
		delete m_pEditorCfgParam;
		m_pEditorCfgParam = NULL;
	}
}

void HMEditorRoot::_Initial() {
	//
	m_pEditorData->Register( m_pEditorPickEngine );
	m_pEditorData->Register( m_pEditorLayoutEngine );
	m_pEditorData->Register( m_pEditorCaretEngine );
	m_pEditorData->Register( m_pEditorDrawStuffObjTrigger );
	m_pEditorData->Register( m_pEditorDrawGifEngine );
	m_pEditorWndMsgSink->Register( m_pEditorWMPMisc );
	m_pEditorWndMsgSink->Register( m_pEditorWMPCursor );
	m_pEditorWndMsgSink->Register( m_pEditorWMPZoomScale );
	m_pEditorWndMsgSink->Register( m_pEditorPickEngine );
	m_pEditorWndMsgSink->Register( m_pEditorCaretEngine );
	m_pEditorWndMsgSink->Register( m_pEditorDrawGifEngine );
	m_pEditorWndMsgSink->Register( m_pEditorFocusEngine );
	m_pEditorWndMsgSink->Register( m_pEditorWMPCaretObj );
	m_pEditorWndMsgSink->Register( m_pEditorWMPStuffObj );
	m_pEditorWndMsgSink->Register( m_pEditorWMPCmd );
	m_pEditorWndMsgSink->Register( m_pEditorWMPClipBoard );
	m_pEditorWndMsgSink->Register( m_pEditorWMPKeyboardInput );
	m_pEditorWndMsgSink->Register( m_pEditorWMPIME );
	m_pEditorView->Register( m_pEditorLayoutEngine );
	m_pEditorView->Register( m_pEditorCaretEngine );
	m_pEditorView->Register( m_pEditorDrawGifEngine );
	m_pEditorView->Register( m_pEditorDrawStuffObjTrigger );
	m_pEditorView->GetCanvas()->Register( m_pEditorCaretEngine );
	m_pEditorView->GetCanvas()->Register( m_pEditorViewOriginEngine );
	m_pEditorPickEngine->Register( m_pEditorCaretEngine );
	m_pEditorPickEngine->Register( m_pEditorViewOriginEngine );
	m_pEditorCaretEngine->Register( m_pEditorViewOriginEngine );
	m_pEditorCaretEngine->Register( m_pEditorPickEngine );
	m_pEditorCfgParam->Register( m_pEditorLayoutEngine );
	m_pEditorCfgParam->Register( m_pEditorDrawStuffObjTrigger );
	m_pEditorCfgParam->Register( m_pEditorCaretEngine );
	m_pEditorCfgParam->Register( m_pEditorController );

}