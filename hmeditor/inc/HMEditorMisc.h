#ifndef __HMEDITORMISC_H__
#define __HMEDITORMISC_H__
#include "HMEditorDefs.h"
#include "tchar.h"
#include <string>
#include <deque>
//
class HMEditorCanvas;
class HMEditorRoot;
class PosObjBase;
class StuffObjBase;
namespace Json {
	class Value;
}
class CDataImportJson;
//
unsigned int GetCanvasFontCellHeight( HMEditorCanvas* pEditorCanvas, unsigned int uZoomScale );
//
#ifndef GET_X_LPARAM
#	define GET_X_LPARAM( lParam ) (INT16)LOWORD( lParam )
#endif //GET_X_LPARAM
//
#ifndef GET_Y_LPARAM
#	define GET_Y_LPARAM( lParam ) (INT16)HIWORD( lParam )
#endif //GET_Y_LPARAM

// Modifier-key reads: every Shift/Ctrl check in the engine goes through
// GetAsyncKeyStateOverride, which consults the override table first and
// falls back to ::GetAsyncKeyState. The table exists for the regression
// harness only (keybd_event cannot move the async key state in a
// head-less session); production never sets an override, nothing changes.
SHORT GetAsyncKeyStateOverride( int nVirtKey );
// test seam: nState 1 = force down, 0 = force up, -1 = clear the override
void HMEDITOR_API HMEditorSetKeyStateOverride( int nVirtKey, int nState );

// The comparison is not case-sensitive
int _tcscmp_i( const TCHAR* lhv, const TCHAR* rhv );
void LOWERCASE( TCHAR* pSrc );
//
BOOL IsGifFile( const std::basic_string< TCHAR >& tstrFilePath );
BOOL IsDirectory( const std::basic_string< TCHAR >& tstrDirPath );
//
BOOL IsSameFont( const LOGFONT& lhvlFont, const LOGFONT& rhvlFont );
//
unsigned int HMEDITOR_API GetDeskTopDCYPPI();
unsigned int HMEDITOR_API GetPTHeightFromLogFont( const LOGFONT& lFont );
BOOL HMEDITOR_API CalcInternalAndExternalLeadingOfFont( HFONT hFont, unsigned int& uLeadHeight );
BOOL HMEDITOR_API GetInternalAndExternalLeadingOfLogFont( const LOGFONT& lFont, unsigned int& uLeadHeight );
BOOL HMEDITOR_API GetCurCaretHitTestFont( HMEditorRoot* pEditorRoot, unsigned int& uFontIdHit );
BOOL HMEDITOR_API GetCurCaretHitTestTextColor( HMEditorRoot* pEditorRoot, COLORREF& txtClr );
BOOL HMEDITOR_API GetPosObjHitTestFont( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObj, unsigned int& uFontIdHit );
BOOL HMEDITOR_API GetPosObjHitTestTextColor( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObj, COLORREF& txtClr );
BOOL HMEDITOR_API CreateZoomScaledFontId( HMEditorRoot* pEditorRoot, unsigned int uFontIdOrigin, unsigned int& uFontIdZoomScale );
//
BOOL HMEDITOR_API GetClipboardTextA( std::string& strData );
BOOL HMEDITOR_API GetClipboardTextW( std::basic_string< WCHAR >& wstrData );
#ifdef _UNICODE
#define GetClipboardTextT GetClipboardTextW
#else
#define GetClipboardTextT GetClipboardTextA
#endif //_UNICODE
BOOL HMEDITOR_API SetClipboardTextT( const std::basic_string< TCHAR >& tstrData );
//
BOOL HMEDITOR_API ExportDataJson( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjBegin, const PosObjBase* pPosObjEnd, std::string& strDataExportJson );
BOOL HMEDITOR_API GetPureTextFromDataExport( const Json::Value& valRootDataExportJson, std::basic_string< TCHAR >& tstrData );
BOOL HMEDITOR_API GetImagePathFromDataExport( const Json::Value& valRootDataExportJson, unsigned int uIndexImage, std::basic_string< TCHAR >& tstrImagePath );
//
BOOL HMEDITOR_API HMEditorDataExportJson2ClipBoard( const std::string& strDataExportJson );
//
void HMEditorDoPaste( HMEditorRoot* pEditorRoot );
void HMEditorDoCopy( HMEditorRoot* pEditorRoot );
void HMEditorDoCut( HMEditorRoot* pEditorRoot );
//
BOOL HMEDITOR_API CreatePosObj( HMEditorRoot* pEditorRoot, POINT ptInCavans, PosObjBase** ppPosObjNew );
BOOL HMEDITOR_API InsertRawTextT( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjInsert, const std::basic_string< TCHAR >& tstrRawText, unsigned int uFontId, COLORREF txtColor, BOOL bSetPickState = FALSE );
BOOL HMEDITOR_API SetPickState( HMEditorRoot* pEditorRoot, unsigned int uStuffObjIdForward, unsigned int uStuffObjIdBackward );
BOOL HMEDITOR_API GetPickedStuffObjIds( HMEditorRoot* pEditorRoot, std::deque< unsigned int >& containerStuffObjIds );
//
BOOL HMEDITOR_API CreateStuffObjString( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson );
BOOL HMEDITOR_API CreateStuffObjTab( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson );
BOOL HMEDITOR_API CreateStuffObjImage( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson );
BOOL HMEDITOR_API CreateStuffObjLineFeed( const Json::Value& valData, StuffObjBase** ppStuffObjNew, CDataImportJson* pDataImportJson );

#endif //__HMEDITORMISC_H__
