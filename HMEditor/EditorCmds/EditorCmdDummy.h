#ifndef __EDITORCMDDUMMY_H__
#define __EDITORCMDDUMMY_H__
#include "HMEditorCmdBase.h"
#include "tchar.h"
#include "HMEditorController.h"
#include "HMEditorData.h"
#include "HMEditorView.h"

class CEditorCmdDummy : public HMEditorCmdBase {
public:
	CEditorCmdDummy( TCHAR tchData, HMEditorController* pEditorController, HMEditorData* pEditorData, HMEditorView* pEditorView, HMEditorLayoutEngine* pEditorLayoutEngine );
	virtual ~CEditorCmdDummy();

	// interface 
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();
	
protected:
	TCHAR m_tchData;
	HMEditorController* m_pEditorController;
	HMEditorData* m_pEditorData;
	HMEditorView* m_pEditorView;
	HMEditorLayoutEngine* m_pEditorLayoutEngine;
};

class CEditorCmdDummy2 : public CEditorCmdDummy {
public:
	CEditorCmdDummy2( TCHAR tchData, HMEditorController* pEditorController, HMEditorData* pEditorData, HMEditorView* pEditorView, HMEditorLayoutEngine* pEditorLayoutEngine );
	virtual ~CEditorCmdDummy2();

	// interface 
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();
};

class CEditorCmdDummy3 : public CEditorCmdDummy {
public:
	CEditorCmdDummy3( TCHAR tchData, HMEditorController* pEditorController, HMEditorData* pEditorData, HMEditorView* pEditorView, HMEditorLayoutEngine* pEditorLayoutEngine );
	virtual ~CEditorCmdDummy3();

	// interface 
public:
	virtual BOOL Execute();
	virtual BOOL Rollback();
};

#endif //__EDITORCMDDUMMY_H__