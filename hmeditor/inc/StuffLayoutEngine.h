#ifndef __STUFFLAYOUTENGINE_H__
#define __STUFFLAYOUTENGINE_H__
#include <deque>
//
class HMEditorData;
class StuffObjBase;
class HMEditorCanvas;
//
struct CanvasLineInfo {
	typedef unsigned int stuffobj_Id_type;
	typedef std::deque< stuffobj_Id_type > stuffobjid_container_type;
	CanvasLineInfo();
	~CanvasLineInfo();

	stuffobjid_container_type m_containerStuffObjId;
	unsigned int m_uHeight;
	unsigned int m_uEndPosition;
};
//
class StuffLayoutEngine {
public:
	typedef std::deque< CanvasLineInfo* > canvaslineinfo_container_type;
public:
	StuffLayoutEngine();
	virtual ~StuffLayoutEngine();
	
public:
	BOOL CalcNewStuffObjPosition( HMEditorData* pEditorData, StuffObjBase* pStuffObj );
	BOOL UpdateAllStuffObjPosition( HMEditorData* pEditorData, HMEditorCanvas* pEditorCanvas, unsigned int uNewCanvasWidth );
	
protected:
	CanvasLineInfo* _GetEndLineInfo();
	CanvasLineInfo* _PushBackNewLine();
	void _Reset();
	void _Clear();
	BOOL _GetLineTopPositon( unsigned int uIndexLine, unsigned int& uLineTopPos ) const;
	BOOL _GetLineTopPositon( const CanvasLineInfo* pLineInfo, unsigned int& uLineTopPos ) const;
	BOOL _LineInfo2LineIndex( const CanvasLineInfo* pLineInfo, unsigned int& uLineIndex ) const;
	BOOL _CalcNewStuffObjPosition( HMEditorData* pEditorData, StuffObjBase* pStuffObj );
	BOOL _FillWholeLineStuff( HMEditorData* pEditorData, StuffObjBase* pStuffObj );
	
protected:
	canvaslineinfo_container_type m_containerCanvasLineInfo;
	unsigned int m_uCanvasWidth;
};

#endif //__STUFFLAYOUTENGINE_H__