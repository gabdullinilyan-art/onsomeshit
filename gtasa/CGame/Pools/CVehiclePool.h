#ifndef CVEHICLEPOOL_H
#define CVEHICLEPOOL_H

#include "CPhysicalPool.h"
#include "../CVehicle.h"

class CVehiclePool : public CPhysicalPool< CVehicle > {
public:
	/// Чинит транспорт. Не восстанавливает HP
	void fix();
	/// Воспроизведение гудка
	void playCarHorn();

	/**
	 * @brief Устанавливает количество ХП транспорту
	 * @param hp количество ХП
	 */
	void setHitpoints( float hp );

	/// Чинит транспорт с восстановлением ХП до 1000
	void repair();

	/// Закрывает машины?
	void lockCar();

	void setAngularVelocity( RwV3D angularVelocity );

	int getScmHandle( CVehicle *veh );

	void kickOffDrivers();
	void kickOffPassengers();
	void kickOffAll();
};

#endif // CVEHICLEPOOL_H
