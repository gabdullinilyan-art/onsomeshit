#include "SRDescent.h"

SRDescent::SRDescent( SRDescent *parent ) { setParent( parent ); }

SRDescent::~SRDescent() {
	for ( auto &chield : _chields ) {
		if ( chield != nullptr ) {
			delete chield;
			chield = nullptr;
		}
	}
	_chields.clear();
}

const SRDescent *SRDescent::parent() { return _parent; }

void SRDescent::setParent( SRDescent *parent ) {
	if ( parent == nullptr ) return;

	if ( _parent != nullptr ) _parent->removeChield( this );
	_parent = parent;
	_parent->addChield( this );
}

void SRDescent::addChield( SRDescent *chield ) {
	if ( chield != nullptr ) _chields.push_back( chield );
}

bool SRDescent::removeChield( SRDescent *chield ) {
	if ( _parent != nullptr && chield != nullptr ) return deque_removeOne( _chields, chield );
	return false;
}
