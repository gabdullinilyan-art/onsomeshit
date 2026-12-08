#include "CVehiclePool.h"

void CVehiclePool::fix() {
	for ( int i = 0; i < this->getCount(); ++i )
		if ( this->atIndex( i ) != nullptr )
			this->atIndex( i )->fix();
}

void CVehiclePool::playCarHorn() {
	for ( int i = 0; i < this->getCount(); ++i )
		if ( this->atIndex( i ) != nullptr )
			this->atIndex( i )->playCarHorn();
}

void CVehiclePool::setHitpoints( float hp ) {
	for ( int i = 0; i < this->getCount(); ++i )
		if ( this->atIndex( i ) != nullptr )
			this->atIndex( i )->setHitpoints( hp );
}

void CVehiclePool::repair() {
	for ( int i = 0; i < this->getCount(); ++i )
		if ( this->atIndex( i ) != nullptr )
			this->atIndex( i )->repair();
}

void CVehiclePool::lockCar() {
	for ( int i = 0; i < this->getCount(); ++i )
		if ( this->atIndex( i ) != nullptr )
			this->atIndex( i )->lockCar();
}

void CVehiclePool::setAngularVelocity( RwV3D angularVelocity ) {
	for ( int i = 0; i < this->getCount(); ++i )
		if ( this->atIndex( i ) != nullptr )
			this->atIndex( i )->setAngularVelocity( angularVelocity );
}

int CVehiclePool::getScmHandle( CVehicle *veh ) {
	typedef int( __thiscall * CVehiclePool__getHandle )( CVehiclePool * _this, CVehicle * veh );
	return ( CVehiclePool__getHandle( 0x424160 ) )( this, veh );
}

void CVehiclePool::kickOffDrivers() {
	for ( int i = 0; i < this->getCount(); ++i )
		if ( this->atIndex( i ) != nullptr )
			this->atIndex( i )->kickOffDriver();
}

void CVehiclePool::kickOffPassengers() {
	for ( int i = 0; i < this->getCount(); ++i )
		if ( this->atIndex( i ) != nullptr )
			this->atIndex( i )->kickOffPassengers();
}

void CVehiclePool::kickOffAll() {
	for ( int i = 0; i < this->getCount(); ++i )
		if ( this->atIndex( i ) != nullptr )
			this->atIndex( i )->kickOffAll();
}
