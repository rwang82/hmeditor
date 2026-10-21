#ifndef __POSOBJBASE_H__
#define __POSOBJBASE_H__
#include "HMEditorDefs.h" 
//////////////////////////////////////////////////////////////////////////
class StuffObjBase;
class HMEditorRoot;
class CPosObjTxtSeg;
class CPosObjStone;
class CPosObjBegin;
//////////////////////////////////////////////////////////////////////////
class HMEDITOR_API PosObjBase {
public:
	enum ENUMDIRECTIONTYPE { EDIRECTION_LEFT = 0, EDIRECTION_RIGHT };
public:
	PosObjBase();
	virtual ~PosObjBase();

public:
	virtual unsigned int GetType() const = 0;
	virtual BOOL HitTest( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const = 0;
	virtual BOOL GetPickStartStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const = 0;
	virtual BOOL GetPickEndStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const = 0;
	virtual BOOL GetPosition( unsigned int& uCLIndex, unsigned int& uXPosInCanvas, unsigned int& uStuffObjHeight, const HMEditorRoot* pEditorRoot ) const = 0;
	virtual PosObjBase* Clone() const = 0;
	virtual BOOL MoveStep( ENUMDIRECTIONTYPE eDirection, HMEditorRoot* pEditorRoot ) = 0;
	virtual BOOL InsertStuffObj( HMEditorRoot* pEditorRoot, StuffObjBase* pStuffObjInsert ) const = 0;
	virtual BOOL InsertStuffObjs( HMEditorRoot* pEditorRoot, StuffObjBase* aryStuffObj[], unsigned int uStuffObjCount ) const = 0;

public:
	BOOL IsEqual( const PosObjBase* pPosObjDest, const HMEditorRoot* pEditorRoot ) const;
	BOOL IsLessEqual( const PosObjBase* pPosObjDest, const HMEditorRoot* pEditorRoot ) const;

};
//////////////////////////////////////////////////////////////////////////
class HMEDITOR_API CPosObjTxtSeg : public PosObjBase {
//	friend class CaretObjTxtSeg;
public:
	CPosObjTxtSeg( unsigned int uStuffObjId, unsigned int uPosCharIndex, unsigned int uCLIndexWeak );
	virtual ~CPosObjTxtSeg();

public:
	virtual unsigned int GetType() const { return POSOBJTYPE_TXTSEG; };
	virtual BOOL HitTest( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const;
	virtual BOOL GetPickStartStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const;
	virtual BOOL GetPickEndStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const;
	virtual BOOL GetPosition( unsigned int& uCLIndex, unsigned int& uXPosInCanvas, unsigned int& uStuffObjHeight, const HMEditorRoot* pEditorRoot ) const;
	virtual PosObjBase* Clone() const;
	virtual BOOL MoveStep( ENUMDIRECTIONTYPE eDirection, HMEditorRoot* pEditorRoot );
	virtual BOOL InsertStuffObj( HMEditorRoot* pEditorRoot, StuffObjBase* pStuffObjInsert ) const;
	virtual BOOL InsertStuffObjs( HMEditorRoot* pEditorRoot, StuffObjBase* aryStuffObj[], unsigned int uStuffObjCount ) const;
	//virtual BOOL CreateForwardNoPickPart( HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjNoPickPart ) const ;
	//virtual BOOL CreateBackwardNoPickPart( HMEditorRoot* pEditorRoot, StuffObjBase** ppStuffObjNoPickPart ) const ;

public:
	unsigned int GetStuffObjId() { return m_uStuffObjId; }
	unsigned int GetPosCharIndex() { return m_uPosCharIndex; }
	unsigned int GetCLIndexWeak() { return m_uCLIndexWeak; }
 	
private:
	BOOL _GetPosition( unsigned int& uCLIndex, unsigned int& uXPosInCanvas, HMEditorRoot* pEditorRoot ) const;

private:
	unsigned int m_uStuffObjId;
	unsigned int m_uPosCharIndex;
	unsigned int m_uCLIndexWeak;
};
//////////////////////////////////////////////////////////////////////////
class HMEDITOR_API CPosObjStone : public PosObjBase {
public:
	enum ENUMSIDETYPE { ESIDETYPE_LEFT = 0, ESIDETYPE_RIGHT };
public:
	CPosObjStone( unsigned int uStuffObjIndex, ENUMSIDETYPE eSide = ESIDETYPE_LEFT );
	virtual ~CPosObjStone();

public:
	virtual unsigned int GetType() const { return POSOBJTYPE_STONE; };
	virtual BOOL HitTest( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const;
	virtual BOOL GetPickStartStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const;
	virtual BOOL GetPickEndStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const;
	virtual BOOL GetPosition( unsigned int& uCLIndex, unsigned int& uXPosInCanvas, unsigned int& uStuffObjHeight, const HMEditorRoot* pEditorRoot ) const;
	virtual PosObjBase* Clone() const;
	virtual BOOL MoveStep( ENUMDIRECTIONTYPE eDirection, HMEditorRoot* pEditorRoot );
	virtual BOOL InsertStuffObj( HMEditorRoot* pEditorRoot, StuffObjBase* pStuffObjInsert ) const;
	virtual BOOL InsertStuffObjs( HMEditorRoot* pEditorRoot, StuffObjBase* aryStuffObj[], unsigned int uStuffObjCount ) const;

public:
	unsigned int GetStuffObjIndex() { return m_uStuffObjIndex; }

public:
	unsigned int m_uStuffObjIndex;
	ENUMSIDETYPE m_eSide;
};
//////////////////////////////////////////////////////////////////////////
class HMEDITOR_API CPosObjBegin : public PosObjBase {
public:
	CPosObjBegin();
	virtual ~CPosObjBegin();
	
public:
	virtual unsigned int GetType() const { return POSOBJTYPE_BEGIN; };
	virtual BOOL HitTest( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const;
	virtual BOOL GetPickStartStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const;
	virtual BOOL GetPickEndStuffObjIndex( unsigned int& uStuffObjIndex, HMEditorRoot* pEditorRoot ) const;
	virtual BOOL GetPosition( unsigned int& uCLIndex, unsigned int& uXPosInCanvas, unsigned int& uStuffObjHeight, const HMEditorRoot* pEditorRoot ) const;
	virtual PosObjBase* Clone() const;
	virtual BOOL MoveStep( ENUMDIRECTIONTYPE eDirection, HMEditorRoot* pEditorRoot );
	virtual BOOL InsertStuffObj( HMEditorRoot* pEditorRoot, StuffObjBase* pStuffObjInsert ) const;
	virtual BOOL InsertStuffObjs( HMEditorRoot* pEditorRoot, StuffObjBase* aryStuffObj[], unsigned int uStuffObjCount ) const;

};


#endif //__POSOBJBASE_H__