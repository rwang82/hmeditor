#include "stdafx.h"
#include "PatternObserver.h"

HMSubject::HMSubject() {}

HMSubject::~HMSubject() {}

void HMSubject::Notify( event_id_type idEvent, LPARAM pEventParam, LPARAM pEventParam2 ) {
	observer_container_type::iterator itObs, iendObs;
	BOOL bContinue;
	
	bContinue = TRUE;
	iendObs = m_containerObserver.end();
	for ( itObs = m_containerObserver.begin(); itObs!=iendObs; ++itObs ) {
		(*itObs)->Update( this, idEvent, pEventParam, pEventParam2, &bContinue );
		if ( !bContinue )
			break;
	}
}

void HMSubject::Register( HMObserver* pObserver ) {
	if ( _HasRegister( pObserver ) )
		return;
	m_containerObserver.push_back( pObserver );
}

bool HMSubject::HasRegister( HMObserver* pObserver ) const {
	return _HasRegister( pObserver );
}

void HMSubject::UnRegister( HMObserver* pObserver ) {
	if ( !_HasRegister( pObserver ) )
		return;
	observer_container_type::iterator itObs, iendObs;

	iendObs = m_containerObserver.end();
	for ( itObs = m_containerObserver.begin(); itObs!=iendObs; ++itObs ) {
		if ( *itObs == pObserver ) {
			m_containerObserver.erase( itObs );
			return;
		}
	}
}

void HMSubject::EraseAllRegister() {
	if ( m_containerObserver.size() != 0 )
		m_containerObserver.clear();
}

bool HMSubject::_HasRegister( HMObserver* pObserver ) const {
	observer_container_type::const_iterator c_itObs, c_iendObs;

	c_iendObs = m_containerObserver.end();
	for ( c_itObs = m_containerObserver.begin(); c_itObs!=c_iendObs; ++c_itObs ) {
		if ( *c_itObs == pObserver )	
			return true;
	} 
	return false;
}