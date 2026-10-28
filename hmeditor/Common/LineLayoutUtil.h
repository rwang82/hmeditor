#ifndef __LINELAYOUTUTIL_H__
#define __LINELAYOUTUTIL_H__
#include "HMEditorLayoutEngine.h"

class HMEditorRoot;
class StuffObjBase;

// the line-table layout core, shared by the editor layout engine and the
// message-block internal layout: one implementation of the
// offer/new-line/eat dance and the line-table bookkeeping, so a block
// wraps its children exactly the way the editor wraps its document.
class LineLayoutUtil {
public:
	typedef HMEditorLayoutEngine::canvaslineinfo_container_type line_container_type;

public:
	// lay one object into the line table at uLayoutWidth: zoom applied
	// first, space offered line by line, a new line pushed when the
	// object asks for one (a line closing empty takes the canvas font
	// cell height, as the engine always did).
	static BOOL CalcStuffObjPosition( StuffObjBase* pStuffObj, HMEditorRoot* pEditorRoot, unsigned int uLayoutWidth, unsigned int uZoomScale, line_container_type& containerLines );
	static CanvasLineInfo* GetEndLineInfo( line_container_type& containerLines );
	static unsigned int GetLineCount( const line_container_type& containerLines );
	static CanvasLineInfo* GetLineInfo( const line_container_type& containerLines, unsigned int uIndexLine );
	static BOOL GetLineTopPositon( const line_container_type& containerLines, unsigned int uIndexLine, unsigned int& uLineTopPos );
	static BOOL LineInfo2LineIndex( const line_container_type& containerLines, const CanvasLineInfo* pLineInfo, unsigned int& uLineIndex );
	static unsigned int GetTotalHeight( const line_container_type& containerLines );
	static CanvasLineInfo* PushBackNewLine( HMEditorRoot* pEditorRoot, line_container_type& containerLines );
	static void Clear( line_container_type& containerLines );
};

#endif //__LINELAYOUTUTIL_H__
