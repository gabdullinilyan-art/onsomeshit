#include "CAiming.h"

#include <base.h>
#include <cmath>
#include "CCamera.h"

CAiming::CAiming() {
	resetCenter();
	resetTarget();
	resetSpeed();
	resetRange();

	moveX = 0;
	moveY = 0;

	process = g_class.events->onScriptLoop.connect( [this]() { processAiming(); } );
}

CAiming::~CAiming() { g_class.events->onScriptLoop.disconnect( process ); }

bool CAiming::isAimed() {
	updatePos();
	if ( dist2D( currentPos, center ) <= range * 2.0 ) return true;
	return false;
}

bool CAiming::isAimingInProcess() { return ( !isTargetedX || !isTargetedY ); }

void CAiming::setCenter( float X, float Y ) { center = {X, Y}; }

void CAiming::setCenter( RwV2D center ) { this->center = center; }

RwV2D CAiming::getCenter() { return center; }

void CAiming::resetCenter() { center = {339.1f, 179.1f}; }

bool CAiming::setTarget( RwV3D target ) {
	RwV2D ts = ConvertGlobalXYZToGameScreenXY( target );

	if ( dist2D( center, ts ) < range * 2 ) return false;

	if ( dist1D( center.fX, ts.fX ) > range ) isTargetedX = false;
	if ( dist1D( center.fY, ts.fY ) > range ) isTargetedY = false;

	moveX = 0;
	moveY = 0;

	distance = center - ConvertGlobalXYZToGameScreenXY( target );
	if ( distance.fX < 0.0f ) distance.fX *= -1.0f;
	if ( distance.fX < 100.0f ) distance.fX = 100.0f;
	if ( distance.fY < 0.0f ) distance.fY *= -1.0f;
	if ( distance.fY < 100.0f ) distance.fY = 100.0f;

	this->target = target;
	return true;
}

RwV3D CAiming::getTarget() { return target; }

void CAiming::resetTarget() {
	isTargetedX = true;
	isTargetedY = true;
}

void CAiming::setSpeed( double min, double max ) {
	speedMin = min;
	speedMax = max;
}

void CAiming::setSpeed( RwV2D speed ) {
	speedMin = speed.fX;
	speedMax = speed.fY;
}

RwV2D CAiming::getSpeed() { return {float( speedMin ), float( speedMax )}; }

void CAiming::resetSpeed() {
	speedMin = 0.0001;
	speedMax = 0.03;
}

void CAiming::setSpeedMin( double speed ) { speedMin = speed; }

double CAiming::getSpeedMin() { return speedMin; }

void CAiming::resetSpeedMin() { speedMin = 0.0001; }

void CAiming::setSpeedMax( double speed ) { speedMax = speed; }

double CAiming::getSpeedMax() { return speedMax; }

void CAiming::resetSpeedMax() { speedMax = 0.03; }

void CAiming::setRange( double range ) { this->range = range; }

double CAiming::getRange() { return range; }

void CAiming::resetRange() { range = 2.5; }

float CAiming::dist3D( RwV3D pos1, RwV3D pos2 ) {
	pos1 -= pos2;
	return pos1.length();
}

float CAiming::dist2D( RwV2D pos1, RwV2D pos2 ) {
	pos1 -= pos2;
	return pos1.length();
}

float CAiming::dist1D( float pos1, float pos2 ) {
	pos1 -= pos2;
	return ( pos1 < 0.0f ? -pos1 : pos1 );
}

void CAiming::processAiming() {
	if ( isTargetedX && isTargetedY ) return;
	if ( !LOCAL_CAMERA->isSphereVisible( target, 0.1f ) ) return;

	updatePos();
	updateSpeed();
	CVector2D tcam = LOCAL_CAMERA->getTarget();

	if ( !isTargetedX ) {
		if ( currentPos.fX < center.fX ) {
			if ( moveX == 2 )
				isTargetedX = true;
			else {
				tcam.fX += currentSpeedX;
				moveX = 1;
			}
		} else if ( currentPos.fX > center.fX ) {
			if ( moveX == 1 )
				isTargetedX = true;
			else {
				tcam.fX -= currentSpeedX;
				moveX = 2;
			}
		}
	}
	if ( !isTargetedY ) {
		if ( currentPos.fY < center.fY ) {
			if ( moveY == 2 )
				isTargetedY = true;
			else {
				tcam.fY += currentSpeedY;
				moveY = 1;
			}
		} else if ( currentPos.fY > center.fY ) {
			if ( moveY == 2 )
				isTargetedY = true;
			else {
				tcam.fY -= currentSpeedY;
				moveY = 1;
			}
		}
	}

	if ( dist1D( currentPos.fX, center.fX ) < range ) isTargetedX = true;
	if ( dist1D( currentPos.fY, center.fY ) < range ) isTargetedY = true;
	LOCAL_CAMERA->setTarget( tcam );
}

void CAiming::updatePos() { currentPos = ConvertGlobalXYZToGameScreenXY( target ); }

void CAiming::updateSpeed() {
	RwV2D dst = center - currentPos;
	if ( dst.fX < 0.0f ) dst.fX *= -1.0f;
	if ( dst.fY < 0.0f ) dst.fY *= -1.0f;

	if ( dst.fX >= distance.fX ) {
		currentSpeedX = speedMax;
		return;
	}
	if ( dst.fY >= distance.fY ) {
		currentSpeedY = speedMax;
		return;
	}

	double pX = ( 1000.0 / distance.fX ) * dst.fX;
	double pY = ( 1000.0 / distance.fY ) * dst.fY;
	double speedDelta = speedMax - speedMin;

	currentSpeedX = speedMin + ( ( speedDelta / 1000.0 ) * pX );
	currentSpeedY = speedMin + ( ( speedDelta / 1000.0 ) * pY );
}
