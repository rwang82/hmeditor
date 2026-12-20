#include "stdafx.h"
#include "HMEditorGateway.h"
#include "HMEditorRoot.h"
#include "HMEditorData.h"
#include "HMEditorView.h"
#include "HMEditorController.h"
#include "HMEditorCaretEngine.h"
#include "HMEditorLayoutEngine.h"
#include "HMEditorViewOriginEngine.h"
#include "HMEditorPickEngine.h"
#include "HMEditorWndMsgSink.h"
#include "HMEditorFocusHive.h"
#include "HMEditorCfgParam.h"
#include "HMEditorMisc.h"
#include "HMEditorDropTarget.h"
#include "DataImportJson.h"
#include "DataImportRawTextT.h"
#include "StuffObjAttributeBase.h"
#include "FontDepository.h"
#include "CanvasMonitor.h"
#include "EditorWndMsgHook.h"
#include "CaretMonitor.h"
#include "PositionObj.h"
#include "CaretObjBase.h"
#include "StuffObjBase.h"
#include "CmdDeletePickedObjs.h"
#include "CmdDeleteStuffObjArray.h"
#include "CmdSetAttribute.h"
#include "DataExportJson.h"
#include "CFUnicodeTextDropTarget.h"
#include "CFTextDropTarget.h"
#include "CFHMEditorJsonDropTarget.h"
#include "memfuncpack.h"
#include "funcpack.h"
#include <assert.h>

HMEditorGateway::HMEditorGateway( HMEditorRoot* pEditorRoot )
: m_pEditorRoot( pEditorRoot )
, m_pCanvasMonitor( new CanvasMonitor( pEditorRoot ) )
, m_pEditorWndMsgHook( new EditorWndMsgHook() )
, m_pCaretMonitor( new CaretMonitor() )
, m_pEditorDropTarget( new HMEditorDropTarget( pEditorRoot ) ) {
	_Init();
}

HMEditorGateway::~HMEditorGateway() {
	//
	if ( m_pEditorDropTarget )
		delete m_pEditorDropTarget;
	m_pEditorDropTarget = NULL;
	//
	if ( m_pCaretMonitor )
		delete m_pCaretMonitor;
	m_pCaretMonitor = NULL;
	//
	if ( m_pEditorWndMsgHook )
		delete m_pEditorWndMsgHook;
	m_pEditorWndMsgHook = NULL;
	//
	if ( m_pCanvasMonitor )
		delete m_pCanvasMonitor;
	m_pCanvasMonitor = NULL;
}

void HMEditorGateway::_Init() {
	m_pEditorRoot->m_pEditorView->GetCanvas()->Register( m_pCanvasMonitor );
	m_pEditorRoot->m_pEditorWndMsgSink->Register( m_pEditorWndMsgHook );
	m_pEditorRoot->m_pEditorCaretEngine->Register( m_pCaretMonitor );
	//
	m_pEditorDropTarget->RegCFDropTarget2Back( new CCFHMEditorJsonDropTarget() );
	m_pEditorDropTarget->RegCFDropTarget2Back( new CCFUnicodeTextDropTarget() );
	m_pEditorDropTarget->RegCFDropTarget2Back( new CCFTextDropTarget() );
}

void HMEditorGateway::UpdateCaretPos() {
	m_pEditorRoot->m_pEditorCaretEngine->UpdateCaretPos();
}

void HMEditorGateway::SetNewCaretPos( const POINT& ptInClient ) {
	RECT rcViewInClient;
	POINT ptInCanvas;
	HMEditorCanvas* pEditorCanvas = NULL;
	PosObjBase* pNewCarePosObj = NULL;

	m_pEditorRoot->m_pEditorView->GetRect( rcViewInClient );
	if ( !::PtInRect( &rcViewInClient, ptInClient ) )
		return;
	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return;
	if ( !CreatePosObj( ptInCanvas.x, ptInCanvas.y, &pNewCarePosObj ) )
		return;
	CFuncPack fpkDelPosObj( gfnDelAnyObj< PosObjBase >, pNewCarePosObj );
	if ( !pNewCarePosObj ) 
		return;
	
	SetNewCaretPos( pNewCarePosObj );
}

void HMEditorGateway::SetNewCaretPos( const PosObjBase* pPosObj ) {
	if ( !pPosObj ) {
		m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( NULL );
	} else {
		unsigned int uCLIndex;
		unsigned int uXPosHitTest;
		unsigned int uStuffObjHeight;

		if ( !pPosObj->GetPosition( uCLIndex, uXPosHitTest, uStuffObjHeight, m_pEditorRoot ) )
			return;
		m_pEditorRoot->m_pEditorCaretEngine->SetNewCaretPos( uCLIndex, uXPosHitTest );
	}
}


HMEditorRoot* HMEditorGateway::GetEditorRoot() {
	return m_pEditorRoot;
}

const HMEditorRoot* HMEditorGateway::GetEditorRoot() const { 
	return m_pEditorRoot; 
}

BOOL HMEditorGateway::CreateCurCaretPosObj( PosObjBase** ppPosObj ) {
	if ( !ppPosObj ) return FALSE;
	CaretObjBase* pCurCaretObj = NULL;
	PosObjBase* pPosObjTmp = NULL;

	pCurCaretObj = m_pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
	if ( !pCurCaretObj )
		return FALSE;
	
	//
	pPosObjTmp = pCurCaretObj->CreatePosObj();
	if ( !pPosObjTmp ) {
		assert( FALSE );
		return FALSE;
	}
	//
	*ppPosObj = pPosObjTmp;
	return TRUE;
}

void HMEditorGateway::DestroyPosObj( PosObjBase* pPosObj ) {
	if ( !pPosObj )
		return;
	delete pPosObj;
	pPosObj = NULL;
}

unsigned int HMEditorGateway::RegCSCCItem( fnCanvasSizeChangeCallbackType pfnCSCCProc, void* pCSCCParam ) {
	return m_pCanvasMonitor->RegCSCCItem( pfnCSCCProc, pCSCCParam );
}

void HMEditorGateway::UnRegCSCCItem( unsigned int idCSCC ) {
	m_pCanvasMonitor->UnRegCSCCItem( idCSCC );
}

unsigned int HMEditorGateway::RegVLTOCCItem( fnViewLTOriginChangeCallbackType pfnVLTOCCProc, void* pVLTOCCParam ) {
	return m_pCanvasMonitor->RegVLTOCCItem( pfnVLTOCCProc, pVLTOCCParam );
}

void HMEditorGateway::UnRegVLTOCCItem( unsigned int idVLTOCC ) {
	m_pCanvasMonitor->UnRegVLTOCCItem( idVLTOCC );
}

unsigned int HMEditorGateway::RegWMMItem( pfnWndMsgMonitorType pfnWMMProc, void* pWMMParam ) {
	return m_pEditorWndMsgHook->RegWMMItem( pfnWMMProc, pWMMParam );
}

void HMEditorGateway::UnRegWMMItem( unsigned int idWMM ) {
	m_pEditorWndMsgHook->UnRegWMMItem( idWMM );
}

unsigned int HMEditorGateway::RegCOCCItem( fnCaretObjChangingCallbackType pfnCOCCProc, void* pCOCCParam ) {
	return m_pCaretMonitor->RegCOCCItem( pfnCOCCProc, pCOCCParam );
}

BOOL HMEditorGateway::RegStuffObjCreator( const std::string& strDataType, fnCreateStuffObjType pfnStuffObjCreator ) {
	return m_pEditorRoot->m_pEditorCfgParam->RegStuffObjCreator( strDataType, pfnStuffObjCreator );
}

void HMEditorGateway::UnRegCOCCItem( unsigned int idCOCC ) {
	m_pCaretMonitor->UnRegCOCCItem( idCOCC );
}

BOOL HMEditorGateway::IsViewOriginEngineInNeutralGear() {
	return m_pEditorRoot->m_pEditorViewOriginEngine->IsInNeutralGear();
}

void HMEditorGateway::SetViewOriginEngineNeutralGear( BOOL bSet ) {
	if ( bSet )
		m_pEditorRoot->m_pEditorViewOriginEngine->EnterNeutralGear();
	else 
		m_pEditorRoot->m_pEditorViewOriginEngine->ExitNeutralGear();
}

BOOL HMEditorGateway::SetViewLTOriginInCanvas( POINT ptInCanvas ) {
	return m_pEditorRoot->m_pEditorView->GetCanvas()->SetViewLTOriginInCanvas( ptInCanvas );
}

POINT HMEditorGateway::GetViewLTOriginInCanvas() {
	return m_pEditorRoot->m_pEditorView->GetCanvas()->GetViewLTOriginInCanvas();
}

SIZE HMEditorGateway::GetCanvasSize() {
	return m_pEditorRoot->m_pEditorView->GetCanvas()->GetSize();
}

BOOL HMEditorGateway::CalcAllStuffObjTotalHeight( unsigned int uWidthCanvas, unsigned int& uHeightCalc ) {
	return m_pEditorRoot->m_pEditorLayoutEngine->CalcAllStuffObjTotalHeight( uWidthCanvas, uHeightCalc );
}

unsigned int HMEditorGateway::GetCurAllStuffObjTotalHeight() {
	return m_pEditorRoot->m_pEditorLayoutEngine->GetCurAllStuffObjTotalHeight();
}

BOOL HMEditorGateway::InsertStuffObj( const PosObjBase* pPosObj, StuffObjBase* pStuffObjInsert ) {
	TCHAR szMsg[ 160 ];
	if ( !pPosObj || !pStuffObjInsert ) {
		// a host error, not an internal invariant: log and refuse, so the
		// Debug gate (asserts live) does not abort on bad arguments
		_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("HMEditor: InsertStuffObj rejected - NULL pos or object\n") );
		::OutputDebugString( szMsg );
		return FALSE;
	}
	return pPosObj->InsertStuffObjs( m_pEditorRoot, &pStuffObjInsert, 1 );
}

BOOL HMEditorGateway::InsertStuffObjs( const PosObjBase* pPosObj, StuffObjBase* aryStuffObj[], unsigned int uStuffObjCount ) {
	TCHAR szMsg[ 160 ];
	if ( !pPosObj || !aryStuffObj || ( uStuffObjCount == 0 ) ) {
		_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("HMEditor: InsertStuffObjs rejected - NULL pos/objects or zero count\n") );
		::OutputDebugString( szMsg );
		return FALSE;
	}

	return pPosObj->InsertStuffObjs( m_pEditorRoot, aryStuffObj, uStuffObjCount );
}

BOOL HMEditorGateway::InsertRawTxtData( const PosObjBase* pPosObj, unsigned int uFontId, COLORREF txtClr, const TCHAR* szRawData ) {
	TCHAR szMsg[ 160 ];
	if ( !pPosObj || !szRawData || !FONTDEPOSITORY_INSTANCE->HasFont( uFontId ) ) {
		_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("HMEditor: InsertRawTxtData rejected - NULL pos/data or unknown font id %u\n"), uFontId );
		::OutputDebugString( szMsg );
		return FALSE;
	}
	std::basic_string< TCHAR > tstrRawData = szRawData;
	CDataImportRawTextT dataImportRawTextT( tstrRawData, uFontId, txtClr, m_pEditorRoot );
	
	if ( !dataImportRawTextT.CanImport2Editor() )
		return FALSE;
	return dataImportRawTextT.DoImport2Editor( pPosObj );
	//	return RawDataHelp::InsertRawTxtData( m_pEditorRoot, pPosObj, uFontId, txtClr, szRawData );
}

BOOL HMEditorGateway::InsertJsonData( const PosObjBase* pPosObj, const std::string& strDataJson ) {
	TCHAR szMsg[ 160 ];
	if ( !pPosObj ) {
		_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("HMEditor: InsertJsonData rejected - NULL pos\n") );
		::OutputDebugString( szMsg );
		return FALSE;
	}
	CDataImportJson dataImportJson( strDataJson, m_pEditorRoot );

	if ( !dataImportJson.CanImport2Editor() )
		return FALSE;
	return dataImportJson.DoImport2Editor( pPosObj );
}

unsigned int HMEditorGateway::GetStuffObjCount() {
	return m_pEditorRoot->m_pEditorData->GetStuffObjCount();
}

BOOL HMEditorGateway::DelStuffObjs( unsigned int uStuffObjIndex, unsigned int uStuffObjCount ) {
	unsigned int uStuffObjTotal;

	uStuffObjTotal = m_pEditorRoot->m_pEditorData->GetStuffObjCount();
	if ( uStuffObjIndex + uStuffObjCount > uStuffObjTotal ) {
		assert( FALSE );
		return FALSE;
	}
	return m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeleteStuffObjArray >( m_pEditorRoot, uStuffObjIndex, uStuffObjCount );
}

BOOL HMEditorGateway::HasStuffObj( unsigned int idStuffObj ) {
	unsigned int uStuffObjIndex;

	return m_pEditorRoot->m_pEditorData->GetStuffObjIndex( idStuffObj, uStuffObjIndex );
}

BOOL HMEditorGateway::GetPickRange( const PosObjBase** ppPosObjForward, const PosObjBase** ppPosObjBackward ) {
	return m_pEditorRoot->m_pEditorPickEngine->GetPickRange( ppPosObjForward, ppPosObjBackward );
}

BOOL HMEditorGateway::DelStuffObjsPicked() {
	CaretObjBase* pCurCaretObj = NULL;
	BOOL bRet = FALSE;
	//
	if ( m_pEditorRoot->m_pEditorPickEngine->GetPickState() == HMEditorPickEngine::EPICKSTATE_INIT )
		return TRUE; //no stuff object have been picked.
	bRet = m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdDeletePickedObjs >( m_pEditorRoot );
	//
	if ( bRet ) {
		pCurCaretObj = m_pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
		assert( pCurCaretObj );
	}
	return bRet;
}

BOOL HMEditorGateway::IsFocusOwner( ENUMFOCUSTYPE eFocusType ) {
	return FOCUSHIVE_INSTANCE->IsIAmHere( eFocusType, m_pEditorRoot );
}

BOOL HMEditorGateway::HasFocusOwner( ENUMFOCUSTYPE eFocusType ) {
	return FOCUSHIVE_INSTANCE->HasFocusOwner( eFocusType );
}

//
void HMEditorGateway::EnumStuffObjs( fnEnumStuffObjProcType pfnEnumStuffObjProc, void* pEnumStuffObjsParam ) {
	m_pEditorRoot->m_pEditorData->EnumAllStuffObj( pfnEnumStuffObjProc, pEnumStuffObjsParam );
}

HMEditorCanvas* HMEditorGateway::GetCanvas() {
	return m_pEditorRoot->m_pEditorView->GetCanvas();
}


BOOL HMEditorGateway::MoveViewLines( int nLineNumMoveStep, BOOL bPaint ) {
	if ( nLineNumMoveStep == 0 )
		return TRUE;
	POINT ptViewLTOriginInCanvasCur;
	POINT ptViewLTOriginInCanvasNew;
	RECT rcViewInClient;
	unsigned int uViewHeight;
	unsigned int uAllStuffObjTotalHeight;
	unsigned int uCellHeightMoveStep;
	unsigned int uTopViewInCanvasMAX;
	
	uAllStuffObjTotalHeight = m_pEditorRoot->m_pEditorLayoutEngine->GetCurAllStuffObjTotalHeight();
	ptViewLTOriginInCanvasCur = GetViewLTOriginInCanvas();
	m_pEditorRoot->m_pEditorView->GetRect( rcViewInClient );
	if ( ( rcViewInClient.left > rcViewInClient.right ) || ( rcViewInClient.top > rcViewInClient.bottom ) )
		return FALSE;
	uViewHeight = rcViewInClient.bottom - rcViewInClient.top;
	uCellHeightMoveStep = ::GetCanvasFontCellHeight( m_pEditorRoot->m_pEditorView->GetCanvas(), m_pEditorRoot->m_pEditorCfgParam->GetZoomScale() );
	if ( uCellHeightMoveStep == 0 ) {
		assert( FALSE );
		return FALSE;
	}
	if ( nLineNumMoveStep < 0 ) {
		ptViewLTOriginInCanvasNew.x = ptViewLTOriginInCanvasCur.x;
		if ( ptViewLTOriginInCanvasCur.y > (-nLineNumMoveStep)*uCellHeightMoveStep ) {
			ptViewLTOriginInCanvasNew.y = ( ptViewLTOriginInCanvasCur.y - (-nLineNumMoveStep)*uCellHeightMoveStep );
		} else {
			ptViewLTOriginInCanvasNew.y = 0;
		}
	} else {
		if ( uViewHeight >= uAllStuffObjTotalHeight ) {
			uTopViewInCanvasMAX = 0;
		} else {
			uTopViewInCanvasMAX = uAllStuffObjTotalHeight - uViewHeight;
		}
		
		ptViewLTOriginInCanvasNew.x = ptViewLTOriginInCanvasCur.x;
		if ( ptViewLTOriginInCanvasCur.y + (nLineNumMoveStep)*uCellHeightMoveStep < uTopViewInCanvasMAX ) {
			ptViewLTOriginInCanvasNew.y = ptViewLTOriginInCanvasCur.y + (nLineNumMoveStep)*uCellHeightMoveStep;
		} else {
			ptViewLTOriginInCanvasNew.y = uTopViewInCanvasMAX;
		}
	}

	m_pEditorRoot->m_pEditorViewOriginEngine->EnterNeutralGear();
	CMemFuncPack mfpExitNeutralGear( m_pEditorRoot->m_pEditorViewOriginEngine, &HMEditorViewOriginEngine::ExitNeutralGear );
	
	m_pEditorRoot->m_pEditorView->GetCanvas()->SetViewLTOriginInCanvas( ptViewLTOriginInCanvasNew );

	if ( bPaint )
		m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
	return TRUE;
}

//BOOL HMEditorGateway::MoveViewLines( int nLineNumMoveStep, BOOL bPaint ) {
//	POINT ptViewLTOriginInCanvasCur;
//	POINT ptViewLTOriginInCanvasNew;
//	RECT rcViewInWnd;
//	const CanvasLineInfo* pCLInfoHit = NULL;
//	unsigned int uCLCount;
//	unsigned int uCLIndexHit;
//	int nCLIndexViewTopNew;
//	const CanvasLineInfo* pCLInfoViewTopNew = NULL;
//	unsigned int uYPosCLTop;
//	unsigned int uViewHeight;
//	unsigned int uAllStuffObjTotalHeight;
//
//	uAllStuffObjTotalHeight = m_pEditorRoot->m_pEditorLayoutEngine->GetCurAllStuffObjTotalHeight();
//	ptViewLTOriginInCanvasCur = GetViewLTOriginInCanvas();
//	m_pEditorRoot->m_pEditorView->GetRect( rcViewInWnd );
//	if ( ( rcViewInWnd.left > rcViewInWnd.right ) || ( rcViewInWnd.top > rcViewInWnd.bottom ) )
//		return FALSE;
//	uViewHeight = rcViewInWnd.bottom - rcViewInWnd.top;
//	uCLCount = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineCount();
//	if ( uCLCount == 0 )
//		return FALSE;
//	// Notice: HitTest (ptViewLTOriginInCanvasCur.y + 1), "+1" is necessary.
//	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( (ptViewLTOriginInCanvasCur.y + 1), &pCLInfoHit, &uCLIndexHit ) )
//		return FALSE;
//	// calculate ptViewLTOriginInCanvasNew.
//	nCLIndexViewTopNew = ( nLineNumMoveStep + (int)uCLIndexHit );
//	if ( nCLIndexViewTopNew <= 0 ) {
//		ptViewLTOriginInCanvasNew.x = ptViewLTOriginInCanvasCur.x;
//		ptViewLTOriginInCanvasNew.y = 0;
//	} else  {
//		if ( nCLIndexViewTopNew > (int)(uCLCount - 1) )
//			nCLIndexViewTopNew = uCLCount - 1;
//		pCLInfoViewTopNew = m_pEditorRoot->m_pEditorLayoutEngine->GetCanvasLineInfo( nCLIndexViewTopNew );
//		if ( !m_pEditorRoot->m_pEditorLayoutEngine->GetLineTopPositon( nCLIndexViewTopNew, uYPosCLTop ) ) {
//			assert( FALSE );
//			return FALSE;
//		}
//		if ( uYPosCLTop > uAllStuffObjTotalHeight ) {
//			assert( FALSE );
//			return FALSE;
//		}
//		if ( ( uAllStuffObjTotalHeight - uYPosCLTop ) <= uViewHeight ) {
//			ptViewLTOriginInCanvasNew.x = ptViewLTOriginInCanvasCur.x;
//			ptViewLTOriginInCanvasNew.y = uAllStuffObjTotalHeight - uViewHeight;
//		} else {
//			ptViewLTOriginInCanvasNew.x = ptViewLTOriginInCanvasCur.x;
//			ptViewLTOriginInCanvasNew.y = uYPosCLTop;
//		}	
//	}
//
//	m_pEditorRoot->m_pEditorViewOriginEngine->EnterNeutralGear();
//	CMemFuncPack mfpExitNeutralGear( m_pEditorRoot->m_pEditorViewOriginEngine, &HMEditorViewOriginEngine::ExitNeutralGear );
//	
//	m_pEditorRoot->m_pEditorView->GetCanvas()->SetViewLTOriginInCanvas( ptViewLTOriginInCanvasNew );
//
//	if ( bPaint )
//		m_pEditorRoot->m_pEditorView->GetCanvas()->UpdateCanvas2View();
//
//	return TRUE;
//}

void HMEditorGateway::SetEnterNeedCtrl( BOOL bNeedCtrl ) {
	m_pEditorRoot->m_pEditorCfgParam->SetEnterNeedCtrl( bNeedCtrl );
}

void HMEditorGateway::SetReadOnly( BOOL bReadOnly ) {
	m_pEditorRoot->m_pEditorCfgParam->SetReadOnly( bReadOnly );
}

BOOL HMEditorGateway::IsReadOnly() {
	return m_pEditorRoot->m_pEditorCfgParam->IsReadOnly();
}

void HMEditorGateway::HoldKeyboardInputFocus() {
	const HMEditorRoot* pPrevOwner = FOCUSHIVE_INSTANCE->GetFocusOwner( EFOCUSTYPE_KEYBOARD );
	if ( pPrevOwner && ( pPrevOwner != m_pEditorRoot ) ) {
		// the previous holder's visual caret hides: only the keyboard focus
		// holder's caret should blink (chat: input + output on one window)
		( (HMEditorRoot*)pPrevOwner )->m_pEditorCaretEngine->SetPhyCaretVisible( FALSE );
	}
	FOCUSHIVE_INSTANCE->LetMeIn( EFOCUSTYPE_KEYBOARD, m_pEditorRoot );
}

BOOL HMEditorGateway::IsPhyCaretVisible() {
	return m_pEditorRoot->m_pEditorCaretEngine->IsPhyCaretVisible();
}

void HMEditorGateway::SetPhyCaretVisible( BOOL bShow ) {
	m_pEditorRoot->m_pEditorCaretEngine->SetPhyCaretVisible( bShow );
}

void HMEditorGateway::ClearCmdCache() {
	m_pEditorRoot->m_pEditorController->ClearCmdCache();
}

void HMEditorGateway::ClearAllContent() {
	m_pEditorRoot->m_pEditorController->ClearCmdCache();
	m_pEditorRoot->m_pEditorData->DeleteAllStuffObj();
}

void HMEditorGateway::SetAttributes( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, const stuffobjattri_container_type& containerAttri, BOOL bSetPickState ) {
	if ( !pPosObjBegin || !pPosObjEnd || ( containerAttri.size() == 0 ) )
		return;
	
	m_pEditorRoot->m_pEditorController->ExecuteCmd< CCmdSetAttribute >( m_pEditorRoot, pPosObjBegin, pPosObjEnd, containerAttri, bSetPickState );
}

//
unsigned int HMEditorGateway::GetCanUndoCmdCount() {
	return m_pEditorRoot->m_pEditorController->GetCanUndoCmdCount();
}

//
unsigned int HMEditorGateway::GetCanRedoCmdCount() {
	return m_pEditorRoot->m_pEditorController->GetCanRedoCmdCount();
}

//
void HMEditorGateway::DoUndoCmd() {
	m_pEditorRoot->m_pEditorController->UndoCmd();
}

//
void HMEditorGateway::DoRedoCmd() {
	m_pEditorRoot->m_pEditorController->RedoCmd();
}

void HMEditorGateway::DoCut() {
	HMEditorDoCut( m_pEditorRoot );
}

void HMEditorGateway::DoCopy() {
	HMEditorDoCopy( m_pEditorRoot );
}

void HMEditorGateway::DoPaste() {
	HMEditorDoPaste( m_pEditorRoot );
}

void HMEditorGateway::PickAll() {
	m_pEditorRoot->m_pEditorPickEngine->PickAll();
}

BOOL HMEditorGateway::GetCurCursorHitTestStuffObj( const StuffObjBase** ppStuffObjHitTest ) {
	if ( !m_pEditorRoot ) 
		return FALSE;
	POINT ptCursorScreen;
	POINT ptInClient;
	POINT ptInCanvas;
	HMEditorCanvas* pEditorCanvas = NULL;
	const CanvasLineInfo* pCLInfoHitTest = NULL;
	unsigned int uCLIndex;
	StuffObjBase* pStuffObjHitTest = NULL;

	pEditorCanvas = m_pEditorRoot->m_pEditorView->GetCanvas();
	if ( !::GetCursorPos( &ptCursorScreen ) )
		return FALSE;
	ptInClient = ptCursorScreen;
	if ( !::ScreenToClient( m_pEditorRoot->m_pEditorView->GetHWND(), &ptInClient ) )
		return FALSE;
	if ( !pEditorCanvas->PointClient2Canvas( ptInClient, ptInCanvas ) )
		return FALSE;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( ptInCanvas.y, &pCLInfoHitTest, &uCLIndex ) )
		return FALSE;
	if ( !m_pEditorRoot->m_pEditorLayoutEngine->HitTest( uCLIndex, ptInCanvas.x, &pStuffObjHitTest ) )
		return FALSE;
	
	if ( ppStuffObjHitTest )	
		*ppStuffObjHitTest = pStuffObjHitTest;
	return TRUE;
}

//
BOOL HMEditorGateway::GetCurCaretHitTestStuffObj( const StuffObjBase** ppStuffObjHitTest ) {
	if ( !m_pEditorRoot )
		return FALSE;
	CaretObjBase* pCurCaretObj = NULL;
	unsigned int uStuffObjId;
	StuffObjBase* pStuffObjHitTest;

	pCurCaretObj = m_pEditorRoot->m_pEditorCaretEngine->GetCurCaretObj();
	if ( !pCurCaretObj )
		return FALSE;
	if ( !pCurCaretObj->GetHitStuffObjId( uStuffObjId ) )
		return FALSE;
	if ( !m_pEditorRoot->m_pEditorData->GetStuffObjById( uStuffObjId, &pStuffObjHitTest ) )
		return FALSE;
	
	*ppStuffObjHitTest = pStuffObjHitTest;
	return TRUE;
}

BOOL HMEditorGateway::ExportDataJson( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, char* pDataExportJsonBuf, unsigned int& uBufSize ) {
	TCHAR szMsg[ 160 ];
	if ( !pPosObjBegin || !pPosObjEnd ) {
		_sntprintf_s( szMsg, _countof( szMsg ), _TRUNCATE, _T("HMEditor: ExportDataJson rejected - NULL pos\n") );
		::OutputDebugString( szMsg );
		return FALSE;
	}
	// uBufSize carries the host buffer capacity on input; save it before
	// overwriting with the required size, so the capacity check below works.
	unsigned int uBufSizeIn = uBufSize;
	unsigned int uBufSizeNeed;
	std::string strDataExportJson;

	if ( !::ExportDataJson( m_pEditorRoot, pPosObjBegin, pPosObjEnd, strDataExportJson ) ) {
		return FALSE;
	}
	//
	uBufSizeNeed = strDataExportJson.length() + 1;
	uBufSize = uBufSizeNeed;   // report required size in both query and copy modes
	//
	if ( !pDataExportJsonBuf ) {
		return TRUE;   // size-query mode
	}
	if ( uBufSizeIn < uBufSizeNeed ) {
		return FALSE;  // host buffer too small
	}
	strcpy( pDataExportJsonBuf, strDataExportJson.c_str() );
	return TRUE;
}

void HMEditorGateway::FlushPendingLayout() {
	if ( !m_pEditorRoot )
		return;
	m_pEditorRoot->m_pEditorView->FlushPendingLayout();
}

void HMEditorGateway::SetImageCacheTmpDirPath( const std::basic_string< TCHAR>& tstrImageCacheTmpDirPath ) {
	m_pEditorRoot->m_pEditorCfgParam->SetCacheTmpDirPath( tstrImageCacheTmpDirPath );
}

BOOL HMEditorGateway::CreatePosObj( unsigned int uXPosInCanvas, unsigned int uYPosInCanvas, PosObjBase** ppPosObjNew ) {
	return m_pEditorRoot->m_pEditorLayoutEngine->CreatePosObj( uXPosInCanvas, uYPosInCanvas, ppPosObjNew );
}