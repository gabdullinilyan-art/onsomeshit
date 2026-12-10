#ifndef SilentAim_H
#define SilentAim_H

#include "loader/loader.h"
#include <gtasa.hpp>
#include <sys/SRDescent.h>
#include <cfileini.h>

class SilentAim : public SRDescent {
public:
	explicit SilentAim();
	virtual ~SilentAim();


private:
	CCallHook *hook1 = nullptr, *hook2 = nullptr, *hook3 = nullptr;
	CCallHook *hookRot1 = nullptr;

	class ImMenu *securityAlert = nullptr;
	bool securityShowed = false;

	class ImMenu *menu = nullptr;
	class ImMenu *bodyMenu = nullptr;
	class ImButton *bodyPartButton[7]{};
	int editingWeapon = -1;
	class ImCheckBox *holdKey = nullptr;
	class ImInputText *chngCode = nullptr;
	class ImButton *chngKey1 = nullptr;
	class ImButton *chngKey2 = nullptr;
	class ImInputInt *selector = nullptr;
	class ImMenu *weapon[14]{};
	class ImButton *weaponBoneButton[14]{};
	bool lastWindow[14]{};

	class SRNotifications *notif = nullptr;
	bool showNotif = true;
	class CD3DRender *render = nullptr;
	class CD3DFont *font = nullptr;

	int key1 = 'Z', key2 = 'X';
	bool useCombo = true;
	std::deque<int> comboActivation;
	std::string menuCode;

	std::vector<CPed *> playerPool;

	bool processKey1Change = false;
	bool processKey2Change = false;

	bool activate = false;
	bool holdButton = false;
	bool debugAiming = false;
	bool paid = false;

	int debugLevel = 0;

	class CAiming *aim = nullptr;

	float range[14]{};
	bool wallshot[14]{};
	int targetTime[14]{};
	unsigned boneMask[14]{}; // 7 selectable target regions; indices match kBones[] in SilentAim.cpp
	DWORD lockStart = 0;     // время захвата текущей цели (GetTickCount)
	int	  lockDuration = 2500; // сколько мс цель «прилипает» вне FOV после захвата
	bool showFov = true;     // красная окружность FOV на экране
	bool fovFollowTarget = true; // визуально переносить окружность на захваченную цель при прицеливании
	bool edgeExitGuard = true; // отключать перенаправление при движении цели наружу у края FOV
	float edgeExitStartPercent = 80.0f; // внешняя зона, в которой учитывается направление движения
	CPed *trackedFovPed = nullptr;
	float previousFovDistance = 0.0f;
	float fovRadialSpeed = 0.0f; // положительное значение — цель движется к границе
	DWORD previousFovSampleAt = 0;
	bool shotGateBlocked = false;
	bool targetLock = true;  // удерживать цель за пределами FOV, пока держится прицел/огонь
	bool useWeapon[14]{};
	bool shortTarget[14]{};
	int missing[14]{};
	bool norecoil[14]{};
	bool skinRot[14]{};
	bool smothCam[14]{};

	bool wsState = false;
	int curWid = -1;
	class CWeapon *weapInfo = nullptr;

	float originalAngle = 0.0f;
	float targetAngle = 0.0f;
	class CPed *targetPed = nullptr;
	// Sticky target: сохраняет выбранного персонажа между кадрами и выстрелами.
	class CPed *lockedTarget = nullptr;
	DWORD lockExpiresAt = 0;
	RwV3D camTarget{};
	RwV3D posTarget{ 1.0f, 2.0f, 3.0f };
	DWORD lastShot = 0;

	void HookTarget( RwV3D &gun, RwV3D &vec );
	void HookTarget1();
	void HookTarget2();
	void HookTarget3();
	void HookRotation();
	void HookRotation2();
	bool FindTarget( RwV3D &cam, RwV3D &vec, float maxDist = 100.0f );

	void initMenu();
	void loadConfig();
	void saveConfig();	
	CFileIni *config = nullptr;
	void updateCombo();
};

#endif // SilentAim_H
