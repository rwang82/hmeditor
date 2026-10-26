#ifndef __CARETOBJTXTSEG_H__
#define __CARETOBJTXTSEG_H__
#include "CaretObjBase.h"
#include "PositionObj.h"
//
class HMEditorCaretEngine;
//
class CaretObjTxtSeg : public CaretObjBase {
public:
	CaretObjTxtSeg( HMEditorRoot* pEditorRoot, unsigned int uXPosHitTest, unsigned int uStuffObjId, unsigned int uPosCharIndex, unsigned int uCLIndexWeak );
	virtual ~CaretObjTxtSeg();

public:
	virtual BOOL CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas );
	virtual BOOL GetInsertPoint( unsigned int& uStuffObjIndexInsertPoint );
	virtual BOOL GetBackPoint( unsigned int& uStuffObjIndex );
	virtual BOOL GetDeletePoint( unsigned int& uStuffObjIndex );
	virtual BOOL GetHitStuffObjId( unsigned int& uStuffObjId );
	virtual PosObjBase* CreatePosObj();
	virtual void OnWndMsg( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag );
private:
	virtual BOOL _MoveStep( ENUMDIRECTIONTYPE eDirection );

private:
	void _On_WM_KEYDOWN( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag );
	void _On_WM_CHAR( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag );

private:
	void _On_WM_KEYDOWN_VK_RETURN( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag );

private:
	CPosObjTxtSeg m_txtsegPosObj;
};
#endif //__CARETOBJTXTSEG_H__