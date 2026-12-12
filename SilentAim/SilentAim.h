#ifndef SILENTAIM_H
#define SILENTAIM_H

#include <array>
#include <deque>
#include <random>
#include <string>
#include <vector>

#include "loader/loader.h"
#include "ui/Menu.h"
#include <gtasa.hpp>
#include <sys/SRDescent.h>

class SilentAim : public SRDescent {
public:
	SilentAim();
	~SilentAim() override;

private:
	struct TargetCandidate {
		CPed *ped = nullptr;
		RwV3D midWorld{ 0.0f, 0.0f, 0.0f };
		RwV2D midScreen{ 0.0f, 0.0f };
		RwV3D aimWorld{ 0.0f, 0.0f, 0.0f };
		float screenDistToAim = 0.0f;
	};

	CCallHook *hook1 = nullptr;
	CCallHook *hook2 = nullptr;
	CCallHook *hook3 = nullptr;
	CCallHook *hookRot1 = nullptr;

	class SRNotifications *notif = nullptr;
	class CD3DRender *render = nullptr;
	class CD3DFont *font = nullptr;

	std::vector<CPed *> playerPool;
	std::mt19937 rng{ std::random_device{}() };

	bool showNotif = true;
	bool wsState = false;
	bool hasLockedTarget = false;

	int curWid = -1;
	class CWeapon *weapInfo = nullptr;

	float originalAngle = 0.0f;
	float targetAngle = 0.0f;
	float maxRange = 100.0f;

	class CPed *targetPed = nullptr;
	RwV3D posTarget{ 0.0f, 0.0f, 0.0f };

	void initHooks();
	void cleanupHooks();
	void setWallshotPatch( bool enableWall, bool enableVeh );
	void restoreWallshotPatch();

	bool isLocalPlayerReady() const;
	bool isValidEnemyPed( CPed *ped, float maxWorldDist ) const;
	bool computeEnemyMidScreen( CPed *ped, RwV3D &outMidWorld, RwV2D &outMidScreen ) const;
	bool selectTargetBoneWorld( CPed *ped, const ui::SilentAimSettings &cfg, RwV3D &outBonePos ) const;
	bool rollHitChance( float hitChancePercent );
	RwV3D applyRecoilAndSpread( const RwV3D &gunPos, const RwV3D &desiredPos, float hitChancePercent );
	bool findTargetInEnemyFov( const RwV3D &originPos, const ui::SilentAimSettings &cfg, float maxWorldDist, TargetCandidate &outBest );

	void HookTarget( RwV3D &gun, RwV3D &vec );
	void HookTarget1();
	void HookTarget2();
	void HookTarget3();
	void HookRotation();
};

#endif // SILENTAIM_H

