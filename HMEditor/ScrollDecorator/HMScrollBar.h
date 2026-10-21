#ifndef __HMSCROLLBAR_H__
#define __HMSCROLLBAR_H__
#include <map>
//////////////////////////////////////////////////////////////////////////
class HMScrollBar;
struct HMSBWndMsg;
enum ENUMSBDISTRICT {
	ESBDISTRICT_START_BUTTON = 0,
	ESBDISTRICT_END_BUTTON,
	ESBDISTRICT_START_BLANK,
	ESBDISTRICT_END_BLANK,
	ESBDISTRICT_THUMB
} ;
//////////////////////////////////////////////////////////////////////////
class HMSBStateBase {
public:
	HMSBStateBase( HMScrollBar* pScrollBar );
	virtual ~HMSBStateBase();
	
public:
	virtual void OnWndMsg( HMSBWndMsg* pWndMsg ) = 0;
	
protected:
	void _GetBtnStartRect( RECT& rectDest );
	void _GetBtnEndRect( RECT& rectDest );
	BOOL _GetBtnThumbRect( RECT& rectDest );
	BOOL _GetBlankStartRect( RECT& rectDest );
	BOOL _GetBlankEndRect( RECT& rectDest );
	void _SetLBtnDownPoint( const POINT* pPtLBtnDown );
	BOOL _GetLBtnDownPoint( POINT& ptLBtnDown );
	int _GetState();
	BOOL _SetState( int eState );
	int _GetLBtnDownPos();
	unsigned int _GetSpace();
	void _CheckMouseHoverPos( POINT ptCursor );
	void _NotifyLBtnDown( ENUMSBDISTRICT eDistrict );

protected:
	HMScrollBar* m_pScrollBar;
};
//////////////////////////////////////////////////////////////////////////
// HMScrollBar:
//
// horizontal( ESB_HORZ ):
//		|-------------------------------------------------------------------|         ------
//		|	<	|					|	=	|						|	>	|         m_widthRaw
//		|-------------------------------------------------------------------|         ------
//		m_uBtnStartThick		m_uBtnThumbThick					 m_uBtnEndThick
//
//
// vertical( ESB_VERT ):
//		|------|     -----
//		|  ^   |	m_uBtnStartThick 
//		|------|	 -----	
//		|      |	   	
//		|      |		
//		|      |	
//		|      |	   
//		|------|	-----
//		|      |		
//		|  ||  |	m_uBtnThumbThick 
//		|      |		
//		|------|	-----
//		|      |		
//		|      |		
//		|      |		
//		|      |		
//		|      |		
//		|      |		
//		|      |		
//		|      |		
//		|      |		
//		|------|	-----	
//		|  v   |	m_uBtnEndThick	
//		|------|    -----
//
//      |      |
//      m_widthRaw
//
//////////////////////////////////////////////////////////////////////////
typedef void (*pfnScrollPosChangeCallbackType)( HMScrollBar* pScrollBar, int nCurPos, void* pSPCCParam );
typedef void (*pfnSBStateChangeCallbackType)( HMScrollBar* pScrollBar, unsigned int eStateNew, unsigned int eStateOld, void* pSBSCCParam );
typedef void (*pfnSBLBtnDownCallbackType)( HMScrollBar* pScrollBar, ENUMSBDISTRICT eDistrict, void* pSBLBDCParam );
#define SPCCID_INVALID (0)
#define SBSCCID_INVALID (0)
#define SBLBDCID_INVALID (0)
class HMScrollBar {
	friend class HMSBStateBase;
	friend class HMScrollBarImageAdaptorBase;
public:
	typedef enum _ENUMSCROLLTYPE { 
		ESB_HORZ = 0, // Sets standard horizontal scroll bar.
		ESB_VERT      // Sets standard vertical scroll bar.
	} ENUMSCROLLTYPE;
	typedef enum _ENUMHMSBSTATE{
		EHMSBSTATE_INIT = 0,
		EHMSBSTATE_PRESS_BTN_START,
		EHMSBSTATE_PRESS_BTN_END,
		EHMSBSTATE_PRESS_BTN_THUMB,
		EHMSBSTATE_COUNT,
	} ENUMHMSBSTATE;
	typedef enum _ENUMMOUSEHOVERPOS {
		EMHOVERPOS_NONE = 0,
		EMHOVERPOS_BTN_START,
		EMHOVERPOS_BTN_END,
		EMHOVERPOS_BTN_THUMB,
		EMHOVERPOS_COUNT,
	} ENUMMOUSEHOVERPOS;
	struct SPCCItem {
		pfnScrollPosChangeCallbackType m_pfnSPCCProc;
		void* m_pSPCCParam;
	};
	typedef unsigned int spcc_id_type;
	typedef std::map< spcc_id_type, SPCCItem* > spccid2item_map_type;
	struct SBSCCItem {
		pfnSBStateChangeCallbackType m_pfnSBSCCProc;
		void* m_pSBSCCParam;
	};
	typedef unsigned int sbscc_id_type;
	typedef std::map< sbscc_id_type, SBSCCItem* > sbsccid2item_map_type;
	struct SBLBDCItem {
		pfnSBLBtnDownCallbackType m_pfnSBLBDCProc;
		void* m_pSBLBDCParam;
	};
	typedef unsigned int sblbdc_id_type;
	typedef std::map< sblbdc_id_type, SBLBDCItem* > sblbdcid2item_map_type;
public:
	HMScrollBar( ENUMSCROLLTYPE eType );
	virtual ~HMScrollBar();
	
public:
	void OnWndMsg( HMSBWndMsg* pWndMsg );
	
	// operation.
public:
	HMScrollBarImageAdaptorBase* SetImageAdaptor( HMScrollBarImageAdaptorBase* pImageAdaptorNew );
	void AttachWindow( HWND hWnd );
	void Move( int X, int Y, int nWidth, int nHeight, BOOL bRepaint = FALSE );
	void GetRect( RECT& rect );
	void Draw( HDC hDC, const RECT& rectInWndNeedUpdate );
	void Update2Wnd();
	unsigned int GetWidthRaw() { return m_uWidthRaw; }
	void SetWidthRaw( unsigned int uWidthRaw ) { m_uWidthRaw = uWidthRaw; }
	void SetVisible( BOOL bVisible );
	BOOL IsVisible();
	BOOL SetRange( int nStartPos, int nEndPos );
	void GetRange( int& nStartPos, int& nEndPos ) const { nStartPos = m_nStartPos; nEndPos = m_nEndPos; };
	BOOL SetCurPos( int nCurPos, BOOL bRePaint = FALSE, BOOL bNotify2OutSide = TRUE );
	int GetCurPos() const { return m_nCurPos; }
	BOOL SetBtnThumbThick( unsigned int uThumbBtnThick, BOOL bRepaint = FALSE );
	unsigned int GetBtnStartThick() { return m_uBtnStartThick; }
	void SetBtnStartThick( unsigned int uBtnStartThick ) { m_uBtnStartThick = uBtnStartThick; }
	unsigned int GetBtnEndThick() { return m_uBtnEndThick; }
	void SetBtnEndThick( unsigned int uBtnEndThick ) { m_uBtnEndThick = uBtnEndThick; }
	unsigned int GetBtnThumbThick() { return m_uBtnThumbThick; }
	ENUMSCROLLTYPE GetType() { return m_eScrollType; }
	spcc_id_type RegSPCCItem( pfnScrollPosChangeCallbackType pfnSPCCProc, void* pSPCCParam );
	void UnRegSPCCItem( spcc_id_type idSPCC );
	sbscc_id_type RegSBSCCItem( pfnSBStateChangeCallbackType pfnSBSCCProc, void* pSBSCCParam );
	void UnRegSBSCCItem( sbscc_id_type idSBSCC );
	sblbdc_id_type RegSBLBDCItem( pfnSBLBtnDownCallbackType pfnSBLBDCProc, void* pSBLBDCParam );
	void UnRegSBLBDCItem( sblbdc_id_type idSBLBDC );
	
private:
	BOOL _IsPosInRange( int nPosTest ) const;
	void _GetBtnStartRect( RECT& rcBtnStart );
	void _GetBtnEndRect( RECT& rcBtnEnd );
	BOOL _GetBtnThumbRect( RECT& rcBtnThumb );
	BOOL _GetBlankStartRect( RECT& rcBlankStart );
	BOOL _GetBlankEndRect( RECT& rcBlankEnd );
	unsigned int _GetSpace();
	void _SetLBtnDownPoint( const POINT* pPtLBtnDown );
	BOOL _GetLBtnDownPoint( POINT& ptLBtnDown );
	ENUMHMSBSTATE _GetState() { return m_eState; }
	BOOL _SetState( ENUMHMSBSTATE eState );
	void _MarkLBtnDownPos();
	int _GetLBtnDownPos() { return m_nLBtnDownPosMark; };
	BOOL _HasSPCCItem( spcc_id_type idSPCC ) const;
	void _ClearAllSPCCItem();
	void _NotifyCurPosChange();
	void _CheckMouseHoverPos( POINT ptCursor );
	void _SetMouseHoverPos( ENUMMOUSEHOVERPOS eMouseHoverPos );
	BOOL _HasSBSCCItem( sbscc_id_type idSBSCC ) const;
	void _ClearAllSBSCCItem();
	void _NotifyStateChange( ENUMHMSBSTATE eStateNew, ENUMHMSBSTATE eStateOld );
	void _ClearAllSBLBDCItem();
	void _NotifyLBtnDown( ENUMSBDISTRICT eDistrictLBtnDown );
	
private:
	HWND m_hWndAttached;
	ENUMSCROLLTYPE m_eScrollType;
	RECT m_rect;
	unsigned int m_uBtnStartThick;
	unsigned int m_uBtnEndThick;
	unsigned int m_uBtnThumbThick;
	int m_nStartPos;
	int m_nEndPos;
	int m_nCurPos;
	int m_nLBtnDownPosMark; // do a mark record the current position when left button down.
	unsigned int m_uWidthRaw;
	unsigned int m_uFlag;
	HMSBStateBase* m_aryStateProcessors[ EHMSBSTATE_COUNT ];
	ENUMHMSBSTATE m_eState;
	POINT* m_pPtLBtnDown;
	spccid2item_map_type m_mapSPCCId2Item;
	spcc_id_type m_idSPCCBase;
	ENUMMOUSEHOVERPOS m_eMouseHoverPos;
	HMScrollBarImageAdaptorBase* m_pImageAdaptor;
	sbsccid2item_map_type m_mapSBSCCId2Item;
	sbscc_id_type m_idSBSCCBase;
	sblbdcid2item_map_type m_mapSBLBDCId2Item;
	sblbdc_id_type m_idSBLBDCBase;
};

#endif //__HMSCROLLBAR_H__