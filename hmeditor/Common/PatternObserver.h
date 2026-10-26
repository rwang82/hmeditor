#ifndef __PATTERNOBSERVER_H__
#define __PATTERNOBSERVER_H__
#include <deque>
#include "HMEditorDefs.h"

//观察者模式 begin////////////////////////////////////////////////////////////////////////
//类声明
class HMSubject;
//////////////////////////////////////////////////////////////////////////
//类  名 : HMObserver
//功  能 : 观察者
//////////////////////////////////////////////////////////////////////////
class HMEDITOR_API HMObserver
{	
	// interface
public:
	virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) = 0;

public:
	HMObserver(){};
	virtual ~HMObserver(){};
};
//////////////////////////////////////////////////////////////////////////
//类  名 : HMSubject
//功  能 : 被观察者
//////////////////////////////////////////////////////////////////////////
class HMEDITOR_API HMSubject {
public:
	typedef unsigned int event_id_type;
	typedef std::deque< HMObserver* > observer_container_type;

public:
	HMSubject();
	virtual ~HMSubject();
	
public:
	void Notify( event_id_type idEvent, LPARAM pEventParam = NULL, LPARAM pEventParam2 = NULL );
	void Register( HMObserver* pObserver );
	bool HasRegister( HMObserver* pObserver ) const;
	void UnRegister( HMObserver* pObserver );
	void EraseAllRegister();

protected:
	bool _HasRegister( HMObserver* pObserver ) const;

protected:
	observer_container_type m_containerObserver;
};
//观察者模式 end////////////////////////////////////////////////////////////////////////
	 



#endif //__PATTERNOBSERVER_H__