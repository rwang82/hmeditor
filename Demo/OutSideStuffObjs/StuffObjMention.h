#ifndef __STUFFOBJMENTION_H__
#define __STUFFOBJMENTION_H__
#include "StuffObjBase.h"
#include "../DemoDefs.h"
#include <string>
//
#include "../inc/HMEditorDefs.h"
class HMEditorCanvas;
class HMEditorRoot;
class CDataExportJson;
class CDataImportJson;
namespace Json {
	class Value;
}
// the host learns about a click on one of its mention chips
typedef void ( *fnMentionClicked )( unsigned int uUserId, void* pParam );
//
#define MENTION_PAD_X        ( 4 )   // horizontal padding around the text, RAW pixels
#define MENTION_PAD_Y        ( 1 )   // vertical padding
#define MENTION_FRAME        ( 1 )   // frame width
//
// CStuffObjMention: an atomic "@nickname" chip deriving straight from
// StuffObjBase (the contract R29 AtomicObject pins): the caret can only sit
// before or after it, one BACKSPACE removes it whole, a click picks it whole
// and reaches the host through the click sink. Sizing measures the text with
// the canvas font (DT_CALCRECT), so no DLL-internal helper is involved, and
// the selection test uses the exported StuffObjBase::IsInRange.
// Font ownership follows the TxtSeg convention: the chip takes over the
// creator's reference on uFontId and releases it in its destructor.
class CStuffObjMention : public StuffObjBase {
public:
	typedef std::basic_string< TCHAR > string_type;
public:
	CStuffObjMention( const string_type& strNickname, unsigned int uUserId, unsigned int uFontId, HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale = ZOOMSCALE_RAW );
	virtual ~CStuffObjMention();
	// one sink serves every chip of the host
	static void SetClickSink( fnMentionClicked pfnClicked, void* pParam ) { s_pfnClicked = pfnClicked; s_pClickParam = pParam; }
	unsigned int GetUserId() const { return m_uUserId; }
	// the JSON side of the contract (API doc 7.1): the chip writes its node through
	// Accept, and the factory registered on the receiving editor (Gateway::
	// RegStuffObjCreator) rebuilds it - copy, paste, drag and the JSON export all
	// carry it natively
	static BOOL CreateMention( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson );
	virtual BOOL IsJsonExportable() const { return TRUE; }
	virtual void Accept( CDataExportJson* pDataExport ) const;
	const string_type& GetNickname() const { return m_strNickname; }
	// interface
public:
	virtual unsigned int GetHeight();
	virtual unsigned int GetLength();
	virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE );
	virtual unsigned int GetType() const { return STUFFOBJTYPE_MENTION; }
	virtual unsigned int GetZoomScale() { return m_uZoomScaleCur; }
	virtual BOOL IsSupportClickPick() { return TRUE; }
	virtual BOOL CloneInRange( const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjClone ) const;
	virtual void _ReleaseSpace();
protected:
	virtual void _DeleteLocationMetaData( void* pMetaData );
	virtual BOOL _CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData );
	virtual void _MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged );
	virtual void _ClearPickDistrict();
	virtual void _SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot );
	virtual void _SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot );
	virtual void _OnWndMsg( HMEditorWndMsg* pWndMsg, HMEditorRoot* pEditorRoot );
	virtual BOOL _IsNeedMoreSpace( unsigned int& uSpaceNeed );
	virtual HCURSOR _GetHCursor() { return ::LoadCursor( NULL, IDC_HAND ); }
private:
	void _Measure( unsigned int uFontId );
	BOOL _IsPointInside( HMEditorRoot* pEditorRoot, const POINT& ptInClient );
	unsigned int _GetPad() { return MENTION_PAD_X * m_uZoomScaleCur / ZOOMSCALE_RAW; }
private:
	string_type m_strNickname;        // "@nickname", exactly what is drawn
	unsigned int m_uUserId;
	unsigned int m_uFontIdBase;       // the host font, ref-counted (taken over)
	HMEditorCanvas* m_pEditorCanvas;  // for measuring
	unsigned int m_uTextW;            // text extent at the current zoom
	unsigned int m_uTextH;
	unsigned int m_uLengthCur;        // what the layout gave: full width, or the line when wider than a fresh line
	unsigned int m_uZoomScaleCur;
	BOOL m_bSelected;
	BOOL m_bLBtnDown;
	static fnMentionClicked s_pfnClicked;
	static void* s_pClickParam;
};

#endif //__STUFFOBJMENTION_H__
