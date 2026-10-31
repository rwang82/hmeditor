#ifndef __HMEDITORFOCUSHIVE_H__
#define __HMEDITORFOCUSHIVE_H__
#include "HMEditorDefs.h"
#include <map>
//
class HMEditorRoot;
//
class HMEditorFocusHive {
public:
	typedef std::map< ENUMFOCUSTYPE, const HMEditorRoot* > focustype2root_map_type;
	
public:
	BOOL LetMeIn( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot );
	BOOL LetMeOut( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot );
	BOOL IsIAmHere( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot );
	BOOL LetMeOut( const HMEditorRoot* pEditorRoot );
	BOOL HasFocusOwner( ENUMFOCUSTYPE eFocusType );
	const HMEditorRoot* GetFocusOwner( ENUMFOCUSTYPE eFocusType );

private:
	void _Init();
	void _UnInit();
	BOOL _SafeEnterFunc();
	void _SafeExitFunc();
	void _ClearAllRoom();
	BOOL _LetMeIn( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot );
	BOOL _LetMeOut( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot );
	BOOL _IsIAmHere( ENUMFOCUSTYPE eFocusType, const HMEditorRoot* pEditorRoot );
	BOOL _LetMeOut( const HMEditorRoot* pEditorRoot );
	BOOL _HasFocusOwner( ENUMFOCUSTYPE eFocusType );

public:
	static HMEditorFocusHive* GetInstance();
private:
	HMEditorFocusHive();
public:
	~HMEditorFocusHive();

private:
	focustype2root_map_type m_mapFocusType2Root;
	HANDLE m_hEventAccessSafe;
	HANDLE m_hEventCancelAccess;
};

#define FOCUSHIVE_INSTANCE ( HMEditorFocusHive::GetInstance() )



#endif //__HMEDITORFOCUSHIVE_H__