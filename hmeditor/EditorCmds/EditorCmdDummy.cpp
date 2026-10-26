#include "stdafx.h"
#include "EditorCmdDummy.h"
#include "tchar.h"
#include "StuffObjTxtSeg.h"
#include "StuffObjLineFeed.h"
#include <string>

CEditorCmdDummy::CEditorCmdDummy( TCHAR tchData, HMEditorController* pEditorController, HMEditorData* pEditorData, HMEditorView* pEditorView, HMEditorLayoutEngine* pEditorLayoutEngine )
: m_tchData( tchData )
, m_pEditorController( pEditorController )
, m_pEditorData( pEditorData )
, m_pEditorView( pEditorView )
, m_pEditorLayoutEngine( pEditorLayoutEngine ) {
}

CEditorCmdDummy::~CEditorCmdDummy() {

}

BOOL CEditorCmdDummy::Execute() {

	return TRUE;
}

BOOL CEditorCmdDummy::Rollback() {

	return TRUE;
}



CEditorCmdDummy2::CEditorCmdDummy2( TCHAR tchData, HMEditorController* pEditorController, HMEditorData* pEditorData, HMEditorView* pEditorView, HMEditorLayoutEngine* pEditorLayoutEngine )
: CEditorCmdDummy( tchData, pEditorController, pEditorData, pEditorView, pEditorLayoutEngine ) {

}
CEditorCmdDummy2::~CEditorCmdDummy2() {}

BOOL CEditorCmdDummy2::Execute() {

	return TRUE;
}

BOOL CEditorCmdDummy2::Rollback() {
	return CEditorCmdDummy::Rollback();
}

CEditorCmdDummy3::CEditorCmdDummy3( TCHAR tchData, HMEditorController* pEditorController, HMEditorData* pEditorData, HMEditorView* pEditorView, HMEditorLayoutEngine* pEditorLayoutEngine )
: CEditorCmdDummy( tchData, pEditorController, pEditorData, pEditorView, pEditorLayoutEngine ) {

}

CEditorCmdDummy3::~CEditorCmdDummy3() {

}

BOOL CEditorCmdDummy3::Execute() {

	return TRUE;
}

BOOL CEditorCmdDummy3::Rollback() {

	return CEditorCmdDummy::Rollback();
	return TRUE;
}


