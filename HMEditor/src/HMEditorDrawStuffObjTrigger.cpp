#include "stdafx.h"
#include "HMEditorDrawStuffObjTrigger.h"
#include "HMEditorView.h"
#include "HMEditorData.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorEventDefs.h"
#include "HMEditorRoot.h"
#include "StuffObjBase.h"
#include "FuncPack.h"
#include <assert.h>
#include <deque>
#include "tchar.h"
//
static void DrawStuffObjEnumProc( StuffObjBase* pStuffObj, void* pParam );
//
HMEditorDrawStuffObjTrigger::HMEditorDrawStuffObjTrigger( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot ) {

}

HMEditorDrawStuffObjTrigger::~HMEditorDrawStuffObjTrigger() {

}

void HMEditorDrawStuffObjTrigger::Update( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	switch ( idEvent )
	{
	case HMEDITORVIEW_EVENT_MOVE:
		{
			RECT* prcViewInWndNew = NULL;
			RECT* prcViewInWndOld = NULL;
			int nWidthViewNew;
			int nWidthViewOld;

			prcViewInWndNew = (RECT*)pEventParam;
			prcViewInWndOld = (RECT*)pEventParam2;
			nWidthViewNew = prcViewInWndNew->right - prcViewInWndNew->left;
			nWidthViewOld = prcViewInWndOld->right - prcViewInWndOld->left;

			if ( nWidthViewNew == nWidthViewOld )
				return;
			//
			m_pEditorRoot->m_pEditorView->GetCanvas()->_EraseCanvasBK();
			//
			_DrawAllStuffObjInLayoutEngine( FALSE );
		}
		break;
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJ:
		{
			_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJ( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_INSERT_STUFFOBJS:
		{
#ifdef _DEBUG
			DWORD dwTickBegin;
			DWORD dwTickEnd;
			TCHAR szMsg[200];

			dwTickBegin = ::GetTickCount();
#endif //_DEBUG

			_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );

#ifdef _DEBUG
			dwTickEnd = ::GetTickCount();
			_stprintf_s( szMsg, _T("HMEDITORDATA_EVENT_INSERT_STUFFOBJS in HMEditorDrawStuffObjTrigger time:%dms\n"), dwTickEnd - dwTickBegin );
			::OutputDebugString( szMsg );
#endif //_DEBUG
		}
		break;
	case HMEDITORDATA_EVENT_ERASING_STUFFOBJ:
		{
			_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJ( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_ERASING_STUFFOBJS:
		{	
			_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJS( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	case HMEDITORDATA_EVENT_ZOOMSCALE_CHANGE:
		{
			_OnHMEDITORDATA_EVENT_ZOOMSCALE_CHANGE( pSubject, idEvent, pEventParam, pEventParam2, pbContinue );
		}
		break;
	default:
		break;
	}
}


BOOL HMEditorDrawStuffObjTrigger::DrawBackwardStuffObj( unsigned int uStuffObjId ) {
	return _DrawBackwardStuffObj( uStuffObjId );
}

BOOL HMEditorDrawStuffObjTrigger::_DrawBackwardStuffObj( unsigned int uStuffObjId ) {
	StuffObjBase* pStuffObj = NULL;
	StuffObjBase* pStuffObj1st = NULL;
	HMEditorData* pEditorData = NULL;
	HMEditorView* pEditorView = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
	unsigned int uSSLInfoCount;
	const StuffSegmentLocationInfo* pSSLInfo = NULL;
	unsigned int uCLIndex;
	CanvasLineInfo* pCLInfo = NULL;
	HMEditorData::stuffobj_container_type containerStuffObj;
	unsigned int uStuffObjCount;
	unsigned int uStuffObjIdTmp;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;

	pEditorData = m_pEditorRoot->m_pEditorData;
	pEditorView = m_pEditorRoot->m_pEditorView;
	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	pEditorLayoutEngine = m_pEditorRoot->m_pEditorLayoutEngine;
	if ( !pEditorData->GetStuffObjById( uStuffObjId, &pStuffObj ) )
		return FALSE;
	uSSLInfoCount = pStuffObj->GetSSLInfoCount();
	assert( uSSLInfoCount > 0 );
	pSSLInfo = pStuffObj->GetSSLInfo( 0 );
	uCLIndex = pSSLInfo->m_uLineIndex;
	pCLInfo = pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex ); 
	assert( pCLInfo );
	if ( !pCLInfo ) return FALSE;
	uStuffObjCount = pCLInfo->m_containerStuffObjId.size();
	assert( uStuffObjCount > 0 );
	if ( 0 == uStuffObjCount ) return FALSE;
	uStuffObjIdTmp = pCLInfo->m_containerStuffObjId[ 0 ];
	// get containerStuffObj
	if ( !pEditorData->GetStuffObjById( uStuffObjIdTmp, &pStuffObj1st ) )
		return FALSE;
	if ( !pEditorData->GetAllBackwardStuffObj( uStuffObjIdTmp, containerStuffObj ) )
		return FALSE;
	containerStuffObj.push_front( pStuffObj1st );
	

#ifdef _DEBUG
	DWORD dwTickBegin;
	DWORD dwTickEnd;
	TCHAR szMsg[200];

	dwTickBegin = ::GetTickCount();
#endif //_DEBUG
	// erase bk
	if ( !_EraseBackwardCanvasBk( uCLIndex ) )
		return FALSE;

#ifdef _DEBUG
	dwTickEnd = ::GetTickCount();
	_stprintf_s( szMsg, _T("_EraseBackwardCanvasBk time:%dms\n"), dwTickEnd - dwTickBegin );
	::OutputDebugString( szMsg );
	dwTickBegin = dwTickEnd;
#endif //_DEBUG
	// draw all stuff object that need show.
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		pStuffObj = (*itStuffObj);
		assert( pStuffObj );
		if ( !pStuffObj ) 
			continue;
		//
		pStuffObj->Show( m_pEditorRoot, m_pEditorRoot->m_pEditorView->GetCanvas(), FALSE );
	}


#ifdef _DEBUG
	dwTickEnd = ::GetTickCount();
	_stprintf_s( szMsg, _T("all pStuffObj->Show time:%dms\n"), dwTickEnd - dwTickBegin );
	::OutputDebugString( szMsg );
	dwTickBegin = dwTickEnd;
#endif //_DEBUG
	// update canvas content to view.
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();


#ifdef _DEBUG
	dwTickEnd = ::GetTickCount();
	_stprintf_s( szMsg, _T("UpdateCanvas2View time:%dms\n"), dwTickEnd - dwTickBegin );
	::OutputDebugString( szMsg );
#endif //_DEBUG
	return TRUE;
}

void HMEditorDrawStuffObjTrigger::_DrawAllStuffObjInLayoutEngine( BOOL bUpdate2View ) {
	HMEditorLayoutEngine::stuffobjid_container_type containerStuffObjId;
	HMEditorData::stuffobj_container_type containerStuffObj;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	
	m_pEditorRoot->m_pEditorLayoutEngine->GetAllStuffObjIdInLayoutEngine( containerStuffObjId );
	m_pEditorRoot->m_pEditorData->GetStuffObjById( containerStuffObjId, containerStuffObj );

	//
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		(*itStuffObj)->Show( m_pEditorRoot, m_pEditorRoot->m_pEditorView->GetCanvas(), bUpdate2View );
	}
}

void HMEditorDrawStuffObjTrigger::_DrawWholeLineStuffObj( unsigned int uCLIndex, BOOL bUpdate2View ) {
	unsigned int uCLCount;
	CanvasLineInfo* pCLInfo = NULL;
	HMEditorData::stuffobj_container_type containerStuffObj;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;

	uCLCount = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	if ( uCLIndex >= uCLCount ) {
		//assert( FALSE );, 
		// for example, erase the stuff object cause the scrollbar disappear.
		return;
	}
	pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
	if ( !pCLInfo ) {
		assert( FALSE );
		return;
	}
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( pCLInfo->m_containerStuffObjId, containerStuffObj ) ) {
		assert( FALSE );
		return;
	}
	//
	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		(*itStuffObj)->Show( m_pEditorRoot, m_pEditorRoot->m_pEditorView->GetCanvas(), bUpdate2View );
	}
}

void HMEditorDrawStuffObjTrigger::_EraseWholeLineBk( unsigned int uCLIndex, BOOL bUpdate2View ) {
	unsigned int uCLCount;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLTopPos;
	SIZE sizeCanvas;
	RECT rectCL;

	uCLCount = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
	if ( uCLIndex >= uCLCount ) {
		//assert( FALSE ); 
		// for exsample, erase a gif pic, then the scollbar disappear. 
		// so the canvas line index of stuff object have been erased, can be more than uCLCount. 
		return;
	}
	pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
	if ( !pCLInfo ) {
		assert( FALSE );
		return;
	}
	// get uCLTopPos.
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->GetLineTopPositon( uCLIndex, uCLTopPos ) ) {
		assert( FALSE );
		return;
	}
	// get uCLWidth
	sizeCanvas = m_pEditorRoot->m_pEditorView->GetCanvas()->GetSize();
	//
	rectCL.top = uCLTopPos;
	rectCL.bottom = uCLTopPos + pCLInfo->m_uHeight;
	rectCL.left = 0;
	rectCL.right = sizeCanvas.cx;
	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->_EraseCanvasBK( rectCL );
}

void HMEditorDrawStuffObjTrigger::_OnHMEDITORDATA_EVENT_ZOOMSCALE_CHANGE( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_ZOOMSCALE_CHANGE ) {
		assert( FALSE );
		return;
	}

	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->_EraseCanvasBK();
	//
	_DrawAllStuffObjInLayoutEngine( FALSE );

	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
}

void HMEditorDrawStuffObjTrigger::_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJS( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_ERASING_STUFFOBJS ) {
		assert( FALSE );
		return;
	}
	typedef std::deque< unsigned int > stuffobjid_container_type;
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	stuffobjid_container_type* pContainerIdNeedErase;
	stuffobj_container_type containerStuffObj;
	unsigned int uStuffObjId1stNeedErase;
	unsigned int uStuffObjIdLastOneNeedErase;
	unsigned int uSSLInfoCount;
	StuffSegmentLocationInfo* pSSLInfo = NULL;
	StuffObjBase* pStuffObj1stNeedErase = NULL;
	StuffObjBase* pStuffObjLastOneNeedErase = NULL;
	unsigned int uCLIndex1stNeedErase;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLTopPos;
	RECT rcCLInCanvas;
	stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	StuffObjBase* pStuffObj = NULL;

	//
	pContainerIdNeedErase = (stuffobjid_container_type*)pEventParam;
	if ( !pContainerIdNeedErase || ( pContainerIdNeedErase->size() == 0 ) ) {
		assert( FALSE );
		return;
	}
	uStuffObjId1stNeedErase = (*pContainerIdNeedErase)[ 0 ];
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjId1stNeedErase, &pStuffObj1stNeedErase ) ) {
		assert( FALSE );
		return;
	}
	//
	uSSLInfoCount = pStuffObj1stNeedErase->GetSSLInfoCount();
	if ( uSSLInfoCount == 0 ) {
		assert( FALSE );
		return;
	}
	pSSLInfo = pStuffObj1stNeedErase->GetSSLInfo( 0 );
	uCLIndex1stNeedErase = pSSLInfo->m_uLineIndex;
	// draw last line 
	if ( uCLIndex1stNeedErase != 0 ) {
		// if pStuffObjDel is cause later stuff object push to the up level, the stuff objects in up level need redraw too.
		// as CStuffObjLineFeed.
		_EraseWholeLineBk( uCLIndex1stNeedErase - 1, FALSE );
		_DrawWholeLineStuffObj( uCLIndex1stNeedErase - 1, FALSE );
	}
	// draw current line stuff objects before pStuffObj1stNeedErase.
	pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex1stNeedErase );
	if ( !pCLInfo ) {
		// maybe after HMEditorLayoutEngine do some thing. the canvas line have been removed.
		// don't return now, let the code below call UpdateCanvas2View. to erase bk in view.
	} else {
		//
		if ( !m_pEditorRoot->m_pEditorLayoutEngine->GetLineTopPositon( uCLIndex1stNeedErase, uCLTopPos ) ) {
			assert( FALSE );
			return;
		}
		// erase bk
		rcCLInCanvas.top = uCLTopPos;
		rcCLInCanvas.bottom = uCLTopPos + pCLInfo->m_uHeight;
		rcCLInCanvas.left = 0;
		rcCLInCanvas.right = pCLInfo->m_uEndPosition;
		m_pEditorRoot->m_pEditorView->GetCanvas()->_EraseCanvasBK( rcCLInCanvas );
		// draw whole canvas line stuff object before pStuffObjDel.
		containerStuffObj.clear();
		if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( pCLInfo->m_containerStuffObjId, containerStuffObj ) ) {
			assert( FALSE );
			return;
		}
		iendStuffObj = containerStuffObj.end();
		for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
			pStuffObj = (*itStuffObj);
			assert( pStuffObj );
			if ( !pStuffObj ) continue;
			if ( pStuffObj == pStuffObj1stNeedErase )
				break;
			pStuffObj->Show( m_pEditorRoot, m_pEditorRoot->m_pEditorView->GetCanvas(), FALSE );
		}
	}
	// draw backward stuff object after pStuffObjLastOneNeedErase
	uStuffObjIdLastOneNeedErase = (*pContainerIdNeedErase)[ pContainerIdNeedErase->size() - 1 ];
	containerStuffObj.clear();
	if ( !m_pEditorRoot->m_pEditorData->GetAllBackwardStuffObj( uStuffObjIdLastOneNeedErase, containerStuffObj ) )
		return;
	iendStuffObj = containerStuffObj.end(); 
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		(*itStuffObj)->Show( m_pEditorRoot, m_pEditorRoot->m_pEditorView->GetCanvas(), FALSE );
	}
	//
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
}

void HMEditorDrawStuffObjTrigger::_OnHMEDITORDATA_EVENT_ERASING_STUFFOBJ( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	StuffObjBase* pStuffObjDel = NULL;
	StuffObjBase* pStuffObj = NULL;
	HMEditorData* pHMEditorData = NULL;
	HMEditorData::stuffobj_container_type containerStuffObj;
	HMEditorData::stuffobj_container_type::iterator itStuffObj, iendStuffObj;
	unsigned int uCLIndexNeedReDraw;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLTopPos;
	RECT rcCLInCanvas;
	
	pStuffObjDel = (StuffObjBase*)pEventParam;
	pHMEditorData = (HMEditorData*)pSubject;
	if ( !pStuffObjDel || !pHMEditorData )
		return;
	
	// get uCLIndexNeedReDraw.
	if ( pStuffObjDel->GetSSLInfoCount() == 0 ) {
		assert( FALSE );
		return;
	}
	uCLIndexNeedReDraw = pStuffObjDel->GetSSLInfo( 0 )->m_uLineIndex;
	if ( uCLIndexNeedReDraw != 0 ) {
		// if pStuffObjDel is cause later stuff object push to the up level, the stuff objects in up level need redraw too.
		// as CStuffObjLineFeed.
		_EraseWholeLineBk( uCLIndexNeedReDraw - 1, FALSE );
		_DrawWholeLineStuffObj( uCLIndexNeedReDraw - 1, FALSE );
	}
	//
	pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndexNeedReDraw );
	if ( !pCLInfo ) {
		// maybe after HMEditorLayoutEngine do some thing. the canvas line have been removed.
		// don't return now, let the code below call UpdateCanvas2View. to erase bk in view.
	} else {
		//
		if ( !m_pEditorRoot->m_pEditorLayoutEngine->GetLineTopPositon( uCLIndexNeedReDraw, uCLTopPos ) ) {
			assert( FALSE );
			return;
		}
		// erase bk
		rcCLInCanvas.top = uCLTopPos;
		rcCLInCanvas.bottom = uCLTopPos + pCLInfo->m_uHeight;
		rcCLInCanvas.left = 0;
		rcCLInCanvas.right = pCLInfo->m_uEndPosition;
		m_pEditorRoot->m_pEditorView->GetCanvas()->_EraseCanvasBK( rcCLInCanvas );
		// draw whole canvas line stuff object before pStuffObjDel.
		containerStuffObj.clear();
		if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( pCLInfo->m_containerStuffObjId, containerStuffObj ) ) {
			assert( FALSE );
			return;
		}
		iendStuffObj = containerStuffObj.end();
		for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
			pStuffObj = (*itStuffObj);
			assert( pStuffObj );
			if ( !pStuffObj ) continue;
			if ( pStuffObj == pStuffObjDel )
				break;
			pStuffObj->Show( m_pEditorRoot, m_pEditorRoot->m_pEditorView->GetCanvas(), FALSE );
		}
	}
	// draw backward stuff object.
	containerStuffObj.clear();
	if ( !pHMEditorData->GetAllBackwardStuffObj( pStuffObjDel->GetId(), containerStuffObj ) )
		return;

	iendStuffObj = containerStuffObj.end();
	for ( itStuffObj = containerStuffObj.begin(); itStuffObj!=iendStuffObj; ++itStuffObj ) {
		(*itStuffObj)->Show( m_pEditorRoot, m_pEditorRoot->m_pEditorView->GetCanvas(), FALSE );
	}
	m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
}

void DrawStuffObjEnumProc( StuffObjBase* pStuffObj, void* pParam ) {
	HMEditorDrawStuffObjTrigger* pDrawStuffObjTrigger = NULL;
	HMEditorRoot* pEditorRoot = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;

	pDrawStuffObjTrigger = (HMEditorDrawStuffObjTrigger*)pParam;
	pEditorRoot = pDrawStuffObjTrigger->GetEditorRoot();
	pEditorCanvas = pEditorRoot->m_pEditorView->GetCanvas();
	pEditorLayoutEngine  = pEditorRoot->m_pEditorLayoutEngine;
	pStuffObj->Show( pEditorRoot, pEditorCanvas );
}

void HMEditorDrawStuffObjTrigger::_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	if ( idEvent != HMEDITORDATA_EVENT_INSERT_STUFFOBJS ) {
		assert( FALSE );
		return;
	}
	typedef std::deque< StuffObjBase* > stuffobj_container_type;
	stuffobj_container_type* pContainerStuffObj = NULL;
	unsigned int uIndexInsert;
	StuffObjBase* pStuffObj1stInsert = NULL;
	unsigned int uStuffObjIdBeginDraw;
	unsigned int uCLIndexBeginDraw;
	CanvasLineInfo* pCLInfo = NULL;

	pContainerStuffObj = ( stuffobj_container_type* )pEventParam;
	uIndexInsert = pEventParam2;
	if ( !pContainerStuffObj || ( pContainerStuffObj->size() == 0 ) ) {
		assert( FALSE );
		return;
	}
	pStuffObj1stInsert = (*pContainerStuffObj)[ 0 ];
	//
	uStuffObjIdBeginDraw = pStuffObj1stInsert->GetId();
	uCLIndexBeginDraw = pStuffObj1stInsert->GetSSLInfo( 0 )->m_uLineIndex;
	if ( uCLIndexBeginDraw != 0 ) {
		// if insert a enough length stuff object, this object may be push to next line. so last canvas line's height maybe changed. so need update it.
		--uCLIndexBeginDraw;
		pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndexBeginDraw );
		if ( pCLInfo->m_containerStuffObjId.size() != 0 ) {
			uStuffObjIdBeginDraw = pCLInfo->m_containerStuffObjId[ 0 ];
		}
	}

	_DrawBackwardStuffObj( uStuffObjIdBeginDraw );
}

void HMEditorDrawStuffObjTrigger::_OnHMEDITORDATA_EVENT_INSERT_STUFFOBJ( void* pSubject, UINT idEvent, long pEventParam, long pEventParam2, BOOL* pbContinue ) {
	StuffObjBase* pStuffObjInsert = NULL;
	unsigned int uStuffObjIdBeginDraw;
	unsigned int uCLIndexBeginDraw;
	CanvasLineInfo* pCLInfo = NULL;
	
	pStuffObjInsert = (StuffObjBase*)pEventParam;
	if ( !pStuffObjInsert )
		return;
	if ( pStuffObjInsert->GetSSLInfoCount() == 0 ) {
		assert( FALSE );
		return;
	}
	// get uStuffObjIdBeginDraw.
	uStuffObjIdBeginDraw = pStuffObjInsert->GetId();
	uCLIndexBeginDraw = pStuffObjInsert->GetSSLInfo( 0 )->m_uLineIndex;
	if ( uCLIndexBeginDraw != 0 ) {
		// if pStuffObjInsert will cause add a new canvas line, as CStuffObjLineFeed do. we need re draw up level stuff object.
		--uCLIndexBeginDraw;
		pCLInfo = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( uCLIndexBeginDraw );
		if ( pCLInfo->m_containerStuffObjId.size() != 0 ) {
			uStuffObjIdBeginDraw = pCLInfo->m_containerStuffObjId[ 0 ];
		}
	}
	
	_DrawBackwardStuffObj( uStuffObjIdBeginDraw );
}

BOOL HMEditorDrawStuffObjTrigger::_EraseBackwardCanvasBk( unsigned int uCLIndex ) {
	HMEditorData* pEditorData = NULL;
	HMEditorView* pEditorView = NULL;
	HMEditorCanvas* pEditorCanvas = NULL;
	HMEditorLayoutEngine* pEditorLayoutEngine = NULL;
	CanvasLineInfo* pCLInfo = NULL;
	unsigned int uCLTopPos = 0;
	SIZE sizeCanvas;
	RECT rcNeedEraseInCanvas;

	pEditorData = m_pEditorRoot->m_pEditorData;
	pEditorView = m_pEditorRoot->m_pEditorView;
	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	pEditorLayoutEngine = m_pEditorRoot->m_pEditorLayoutEngine;
	// get rcNeedErase.
	pCLInfo = pEditorLayoutEngine->GetCanvasLineInfo( uCLIndex );
	assert( pCLInfo );
	if ( !pCLInfo )
		return FALSE;
	if ( !pEditorLayoutEngine->GetLineTopPositon( uCLIndex, uCLTopPos ) ) 
		return FALSE;
	sizeCanvas = pEditorCanvas->GetSize();
	rcNeedEraseInCanvas.top = uCLTopPos;
	rcNeedEraseInCanvas.left = 0;
	rcNeedEraseInCanvas.right = sizeCanvas.cx;
	rcNeedEraseInCanvas.bottom = sizeCanvas.cy;
	// do erase canvas bk operation.
	pEditorCanvas->_EraseCanvasBK( rcNeedEraseInCanvas );
	
	return TRUE;
}


