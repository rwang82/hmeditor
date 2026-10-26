#include "stdafx.h"
#include "CaretObjBase.h"

CaretObjBase::CaretObjBase( HMEditorRoot* pEditorRoot, unsigned int uXPosHitTest ) 
: m_pEditorRoot( pEditorRoot )
, m_uXPosHitTest( uXPosHitTest ) {

}

CaretObjBase::~CaretObjBase() {};

void CaretObjBase::OnWndMsg( HWND hWnd, unsigned int message, WPARAM wParam, LPARAM lParam, long* plFlag ) {
	if ( plFlag )
		*plFlag &= ~CARETOBJ_OWMFLAG_EATWNDMSG; // cancel CARETOBJ_OWMFLAG_EATWNDMSG flag.
	return;
}

