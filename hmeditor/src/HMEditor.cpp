#include "stdafx.h"
#include "HMEditor.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorController.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorDrawStuffObjTrigger.h"
#include "HMEditorRoot.h"
#include "HMEditorGateway.h"
#include "PicObjDepositoryTS.h"
#include "tchar.h"
//#include "vld.h"

HMEditor::HMEditor()
: m_pEditorRoot( new HMEditorRoot() )
, m_pEditorGateway( new HMEditorGateway( m_pEditorRoot ) )
{}

HMEditor::~HMEditor() {
	//
	if ( m_pEditorGateway ) 
		delete m_pEditorGateway;
	m_pEditorGateway = NULL;
	//
	if ( m_pEditorRoot )
		delete m_pEditorRoot;
	m_pEditorRoot = NULL;

}

WndMsgSinkBase* HMEditor::GetWndMsgSink() {
	return m_pEditorRoot->m_pEditorWndMsgSink;
}

void HMEditor::AttachWindow( HWND hWnd ) {
	m_pEditorRoot->m_pEditorView->AttachWindow( hWnd );
}

void HMEditor::Move( int X, int Y, unsigned int uWidth, unsigned int uHeight, BOOL bRepaint ) {
	m_pEditorRoot->m_pEditorView->Move( m_pEditorRoot->m_pEditorData, X, Y, uWidth, uHeight, bRepaint );
}

void HMEditor::GetRect( RECT& rect ) {
	m_pEditorRoot->m_pEditorView->GetRect( rect );
}

void HMEditor::UpdateView( HDC hDC, const RECT& rectInWnd ) {
	if ( !m_pEditorRoot->m_pEditorView ) return;
	m_pEditorRoot->m_pEditorView->UpdateRect2DC( hDC, rectInWnd );
}

void HMEditor::Update2Wnd() {
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
}

void HMEditorShutdown() {
	CPicObjDepositoryTS* pPicDepository = TSPICOBJDEPOSITORY_INSTANCE;
	if ( pPicDepository )
		pPicDepository->Shutdown();
}