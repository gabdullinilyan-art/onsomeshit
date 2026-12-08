#ifndef CAIMING_H
#define CAIMING_H

#include "methods.h"

class CAiming
{
public:
	CAiming();
	virtual ~CAiming();
	virtual bool isAimed();
	virtual bool isAimingInProcess();

	virtual void setCenter(float X, float Y);
	virtual void setCenter(RwV2D center);
	virtual RwV2D getCenter();
	virtual void resetCenter();

	virtual bool setTarget(RwV3D target);
	virtual RwV3D getTarget();
	virtual void resetTarget();

	virtual void setSpeed(double min, double max);
	virtual void setSpeed(RwV2D speed);
	virtual RwV2D getSpeed();
	virtual void resetSpeed();

	virtual void setSpeedMin(double speed);
	virtual double getSpeedMin();
	virtual void resetSpeedMin();

	virtual void setSpeedMax(double speed);
	virtual double getSpeedMax();
	virtual void resetSpeedMax();

	virtual void setRange(double range);
	virtual double getRange();
	virtual void resetRange();

protected:
	RwV2D center;
	RwV3D target;
	double speedMin;
	double speedMax;
	double range;

	size_t process;

	virtual float dist3D(RwV3D pos1, RwV3D pos2);
	virtual float dist2D(RwV2D pos1, RwV2D pos2);
	virtual float dist1D(float pos1, float pos2);

private:
	bool isTargetedX;
	bool isTargetedY;
	RwV2D currentPos;
	RwV2D distance;
	double currentSpeedX;
	double currentSpeedY;
	byte moveX;
	byte moveY;

	void processAiming();
	void updatePos();
	void updateSpeed();
};

#endif // CAIMING_H
