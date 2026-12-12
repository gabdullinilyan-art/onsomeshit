#include "SilentAim.h"

#include <algorithm>
#include <cmath>

#include <CGame/CAiming.h>
#include <CGame/CWeapon.h>
#include <d3d9/d3drender.h>
#include <d3d9/notifications.h>
#include <d3d9/texture.h>

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kAimScreenX = 339.1f;
constexpr float kAimScreenY = 179.1f;

bool isFiniteVec3( const RwV3D &v ) {
	return std::isfinite( v.fX ) && std::isfinite( v.fY ) && std::isfinite( v.fZ );
}

bool isFiniteVec2( const RwV2D &v ) {
	return std::isfinite( v.fX ) && std::isfinite( v.fY );
}

float normalizeAngleRad( float angle ) {
	while ( angle > kPi ) angle -= 2.0f * kPi;
	while ( angle < -kPi ) angle += 2.0f * kPi;
	return angle;
}

float vec2Dist( const RwV2D &a, const RwV2D &b ) {
	const float dx = a.fX - b.fX;
	const float dy = a.fY - b.fY;
	return std::sqrt( dx * dx + dy * dy );
}

} // namespace

SilentAim::SilentAim() : SRDescent() {
	playerPool.reserve( 210 );

	font = g_class.DirectX->d3d9_CreateFont( "Tahoma", 9 );
	notif = new SRNotifications( font );
	render = g_class.DirectX->d3d9_CreateRender();
	notif->setLimit( 20 );

	initHooks();

	g_class.events->onMainLoop += [this]() {
		ui::Menu *menuUi = ui::Menu::Instance();
		const bool enabled = menuUi && menuUi->isSilentAimEnabled();

		playerPool.clear();
		curWid = -1;
		weapInfo = nullptr;

		if ( !enabled || !isLocalPlayerReady() ) {
			hasLockedTarget = false;
			targetPed = nullptr;
			restoreWallshotPatch();
			return;
		}

		const int rawWeaponType = LOCAL_PLAYER->WeaponSlot[LOCAL_PLAYER->weapon_slot].m_Type;
		if ( rawWeaponType < 22 || rawWeaponType > 38 ) {
			hasLockedTarget = false;
			targetPed = nullptr;
			restoreWallshotPatch();
			return;
		}

		int mappedWid = rawWeaponType - 22;
		if ( mappedWid >= 13 && mappedWid <= 15 ) {
			hasLockedTarget = false;
			targetPed = nullptr;
			restoreWallshotPatch();
			return;
		}
		if ( mappedWid == 16 ) {
			mappedWid = 13;
		}

		CWeapon *info = CWeapon::getWeapon( mappedWid + 22, LOCAL_PLAYER->getWeaponSkillByType( mappedWid ) );
		if ( !info || !std::isfinite( info->weaponRange ) || info->weaponRange <= 0.0f ) {
			hasLockedTarget = false;
			targetPed = nullptr;
			restoreWallshotPatch();
			return;
		}

		curWid = mappedWid;
		weapInfo = info;

		const int pedCount = *reinterpret_cast<const int *>( 0x550FF2 );
		const int boundedCount = std::clamp( pedCount, 0, 512 );
		for ( int i = 0; i < boundedCount; ++i ) {
			CPed *ped = Pools::peds()->atIndexForce( i );
			if ( isValidEnemyPed( ped, weapInfo->weaponRange ) ) {
				playerPool.push_back( ped );
			}
		}

		if ( hasLockedTarget && !isValidEnemyPed( targetPed, weapInfo->weaponRange ) ) {
			hasLockedTarget = false;
			targetPed = nullptr;
		}
	};

	g_class.DirectX->onDraw += [this]() {
		ui::Menu *menuUi = ui::Menu::Instance();
		if ( !menuUi || !menuUi->isSilentAimEnabled() ) return;
		if ( g_vars.isMenuOpened ) return;
		if ( !isLocalPlayerReady() || LOCAL_PLAYER->isDriving() ) return;

		const ui::SilentAimSettings &cfg = menuUi->silentAimSettings();
		if ( !cfg.drawFov ) return;

		const float radiusPx = std::clamp( cfg.fovRadius, 1.0f, 1000.0f );
		for ( CPed *ped : playerPool ) {
			RwV3D midWorld{ 0.0f, 0.0f, 0.0f };
			RwV2D midGame{ 0.0f, 0.0f };
			if ( !computeEnemyMidScreen( ped, midWorld, midGame ) ) continue;

			const RwV2D centerWin = GameScreenToWindowScreen( midGame.fX, midGame.fY );
			if ( !isFiniteVec2( centerWin ) ) continue;

			if ( SUCCEEDED( render->Begin( D3DPT_TRIANGLEFAN ) ) ) {
				render->D3DColor( 0x30000000 );
				render->D3DVertex2f( centerWin.fX, centerWin.fY );
				constexpr int kSegments = 48;
				for ( int i = kSegments; i >= 0; --i ) {
					const float ang = ( 2.0f * kPi / static_cast<float>( kSegments ) ) * static_cast<float>( i );
					render->D3DVertex2f(
						centerWin.fX + std::cos( ang ) * radiusPx,
						centerWin.fY + std::sin( ang ) * radiusPx );
				}
				render->End();
			}

			// Контур круга вокруг середины противника
			constexpr int kOutlineSegs = 48;
			for ( int i = 0; i < kOutlineSegs; ++i ) {
				const float a0 = ( 2.0f * kPi / static_cast<float>( kOutlineSegs ) ) * static_cast<float>( i );
				const float a1 = ( 2.0f * kPi / static_cast<float>( kOutlineSegs ) ) * static_cast<float>( i + 1 );
				render->D3DLine(
					centerWin.fX + std::cos( a0 ) * radiusPx,
					centerWin.fY + std::sin( a0 ) * radiusPx,
					centerWin.fX + std::cos( a1 ) * radiusPx,
					centerWin.fY + std::sin( a1 ) * radiusPx,
					0x90FFFFFF );
			}
		}
	};
}

SilentAim::~SilentAim() {
	restoreWallshotPatch();
	cleanupHooks();

	if ( g_class.DirectX ) {
		if ( font ) g_class.DirectX->d3d9_ReleaseFont( font );
		if ( render ) g_class.DirectX->d3d9_ReleaseRender( render );
	}
	delete notif;
	notif = nullptr;
	font = nullptr;
	render = nullptr;
}

void SilentAim::initHooks() {
	hook1 = new CCallHook( reinterpret_cast<void *>( 0x007406C7 ), 5, 0, cp_after, sc_all, e_jmp );
	hook2 = new CCallHook( reinterpret_cast<void *>( 0x00740B24 ), 8, 0, cp_after, sc_all, e_jmp );
	hook3 = new CCallHook( reinterpret_cast<void *>( 0x0060B819 ), 5, 0, cp_after, sc_all, e_jmp );
	hookRot1 = new CCallHook( reinterpret_cast<void *>( 0x00522C26 ), 8, 0, cp_after, sc_all, e_jmp );

	if ( hook1 ) hook1->enable( this, &SilentAim::HookTarget1 );
	if ( hook2 ) hook2->enable( this, &SilentAim::HookTarget2 );
	if ( hook3 ) hook3->enable( this, &SilentAim::HookTarget3 );
	if ( hookRot1 ) hookRot1->enable( this, &SilentAim::HookRotation );
}

void SilentAim::cleanupHooks() {
	delete hook1;
	delete hook2;
	delete hook3;
	delete hookRot1;
	hook1 = nullptr;
	hook2 = nullptr;
	hook3 = nullptr;
	hookRot1 = nullptr;
}

void SilentAim::setWallshotPatch( bool enableWall, bool enableVeh ) {
	const bool wallFlag = !enableWall;
	const bool vehFlag = !( enableWall && enableVeh );

	memsafe::write( reinterpret_cast<void *>( 0x00740701 ), wallFlag );
	memsafe::write( reinterpret_cast<void *>( 0x00740703 ), wallFlag );
	memsafe::write( reinterpret_cast<void *>( 0x00740709 ), wallFlag );
	memsafe::write( reinterpret_cast<void *>( 0x0074B749 ), wallFlag );
	memsafe::write( reinterpret_cast<void *>( 0x0074B74B ), wallFlag );
	memsafe::write( reinterpret_cast<void *>( 0x0074B751 ), wallFlag );

	memsafe::write( reinterpret_cast<void *>( 0x00740707 ), vehFlag );
	memsafe::write( reinterpret_cast<void *>( 0x0074B74F ), vehFlag );
	wsState = enableWall;
}

void SilentAim::restoreWallshotPatch() {
	if ( !wsState ) return;
	setWallshotPatch( false, false );
	wsState = false;
}

bool SilentAim::isLocalPlayerReady() const {
	return LOCAL_PLAYER && LOCAL_PLAYER->isValid() && !LOCAL_PLAYER->isActorDead() && LOCAL_PLAYER->matrix &&
		   isFiniteVec3( LOCAL_PLAYER->matrix->pos );
}

bool SilentAim::isValidEnemyPed( CPed *ped, float maxWorldDist ) const {
	if ( !ped || ped == LOCAL_PLAYER ) return false;
	if ( !ped->isValid() || ped->isActorDead() || !ped->isOnScreen() ) return false;
	if ( !ped->matrix || !isFiniteVec3( ped->matrix->pos ) ) return false;
	if ( !isLocalPlayerReady() ) return false;

	const float dist = ( LOCAL_PLAYER->matrix->pos - ped->matrix->pos ).length();
	if ( !std::isfinite( dist ) || dist > maxWorldDist ) return false;
	return true;
}

bool SilentAim::computeEnemyMidScreen( CPed *ped, RwV3D &outMidWorld, RwV2D &outMidScreen ) const {
	if ( !ped || !ped->matrix || !isFiniteVec3( ped->matrix->pos ) ) return false;

	const RwV3D chest = ped->getBonePos( BodyPed::Torso::Chest );
	const RwV3D throat = ped->getBonePos( BodyPed::Head::Throat );

	RwV3D mid = ped->matrix->pos;
	if ( isFiniteVec3( chest ) && isFiniteVec3( throat ) ) {
		mid.fX = chest.fX;
		mid.fY = chest.fY;
		mid.fZ = 0.5f * ( chest.fZ + throat.fZ );
	} else if ( isFiniteVec3( chest ) ) {
		mid = chest;
	}

	if ( !isFiniteVec3( mid ) ) return false;

	const RwV2D screenPos = ConvertGlobalXYZToGameScreenXY( mid );
	if ( !isFiniteVec2( screenPos ) ) return false;

	outMidWorld = mid;
	outMidScreen = screenPos;
	return true;
}

bool SilentAim::selectTargetBoneWorld( CPed *ped, const ui::SilentAimSettings &cfg, RwV3D &outBonePos ) const {
	if ( !ped || !ped->matrix ) return false;

	// Порядок выбора среди включённых в меню костей; неподтверждённые в gtasa.hpp ID
	// (stomach / точные кисти-стопы) безопасно пропускаются до сверки с заголовками движка.
	struct CandidateBone {
		ui::SilentBone slot;
		RwV3D pos;
		bool valid;
	};

	const RwV3D headPos = ped->getBonePos( BodyPed::Head::Brain );
	const RwV3D neckPos = ped->getBonePos( BodyPed::Head::Throat );
	const RwV3D chestPos = ped->getBonePos( BodyPed::Torso::Chest );
	const RwV3D armLPos = ped->getBonePos( BodyPed::Arms::Left::Elbow );
	const RwV3D armRPos = ped->getBonePos( BodyPed::Arms::Right::Elbow );
	const RwV3D legLPos = ped->getBonePos( BodyPed::Legs::Left::Knee );
	const RwV3D legRPos = ped->getBonePos( BodyPed::Legs::Right::Knee );

	const std::array<CandidateBone, 6> bones{ {
		{ ui::Bone_Head, headPos, isFiniteVec3( headPos ) },
		{ ui::Bone_Neck, neckPos, isFiniteVec3( neckPos ) },
		{ ui::Bone_LeftArm, armLPos, isFiniteVec3( armLPos ) },
		{ ui::Bone_RightArm, armRPos, isFiniteVec3( armRPos ) },
		{ ui::Bone_LeftLeg, legLPos, isFiniteVec3( legLPos ) },
		{ ui::Bone_RightLeg, legRPos, isFiniteVec3( legRPos ) },
	} };

	for ( const CandidateBone &b : bones ) {
		if ( b.slot < 0 || b.slot >= ui::Bone_Count ) continue;
		if ( cfg.bones[b.slot] && b.valid ) {
			outBonePos = b.pos;
			return true;
		}
	}

	// Если выбрана только кость живота (stomach), чей ID в gtasa.hpp не подтверждён по исходникам,
	// откатываемся на центр груди/торса только если включён живот, иначе цель не выбираем.
	if ( cfg.bones[ui::Bone_Stomach] && isFiniteVec3( chestPos ) ) {
		outBonePos = chestPos;
		return true;
	}

	return false;
}

bool SilentAim::rollHitChance( float hitChancePercent ) {
	const float clamped = std::clamp( hitChancePercent, 0.0f, 100.0f );
	if ( clamped >= 99.999f ) return true;
	if ( clamped <= 0.001f ) return false;

	std::uniform_real_distribution<float> dist( 0.0f, 100.0f );
	return dist( rng ) < clamped;
}

RwV3D SilentAim::applyRecoilAndSpread( const RwV3D &gunPos, const RwV3D &desiredPos, float hitChancePercent ) {
	if ( !isFiniteVec3( desiredPos ) ) return desiredPos;

	const float clampedChance = std::clamp( hitChancePercent, 0.0f, 100.0f );
	// При 100% шансе попадания целимся точно в выбранную кость без отдачи и разброса.
	if ( clampedChance >= 99.999f ) {
		return desiredPos;
	}

	if ( !weapInfo || !std::isfinite( weapInfo->weaponRange ) || weapInfo->weaponRange <= 0.0f ) {
		return desiredPos;
	}

	const float step = 4.5f / weapInfo->weaponRange;
	const float dist = ( desiredPos - gunPos ).length();
	const float denom = std::max( 1.0f, 6.0f - ( dist * step ) );
	const float accuracyScale = weapInfo->fAccuracy / denom;
	const float missFactor = ( 100.0f - clampedChance ) / 100.0f;
	const float scatter = std::clamp( accuracyScale * missFactor * 0.25f, 0.0f, 1.5f );

	if ( scatter <= 0.0001f ) {
		return desiredPos;
	}

	std::uniform_real_distribution<float> jitter( -scatter, scatter );
	RwV3D out = desiredPos;
	out.fX += jitter( rng );
	out.fY += jitter( rng );
	out.fZ += jitter( rng );
	return out;
}

bool SilentAim::findTargetInEnemyFov( const RwV3D &originPos, const ui::SilentAimSettings &cfg, float maxWorldDist, TargetCandidate &outBest ) {
	if ( !isLocalPlayerReady() || playerPool.empty() ) return false;
	if ( !isFiniteVec3( originPos ) ) return false;

	const float radiusPx = std::clamp( cfg.fovRadius, 1.0f, 1000.0f );
	const RwV2D aimPt{ kAimScreenX, kAimScreenY };

	bool found = false;
	float bestScreenDist = radiusPx;

	for ( CPed *ped : playerPool ) {
		if ( !isValidEnemyPed( ped, maxWorldDist ) ) continue;

		RwV3D midWorld{ 0.0f, 0.0f, 0.0f };
		RwV2D midGame{ 0.0f, 0.0f };
		if ( !computeEnemyMidScreen( ped, midWorld, midGame ) ) continue;

		// Круг рабочего FOV расположен вокруг середины противника на экране.
		const float distToEnemyMid = vec2Dist( aimPt, midGame );
		if ( !std::isfinite( distToEnemyMid ) || distToEnemyMid > radiusPx ) continue;

		RwV3D boneWorld{ 0.0f, 0.0f, 0.0f };
		if ( !selectTargetBoneWorld( ped, cfg, boneWorld ) ) continue;

		if ( !IsLineOfSightClear( originPos, boneWorld, true, !ped->isDriving(), false, true, false, false, false ) ) {
			continue;
		}

		if ( !found || distToEnemyMid < bestScreenDist ) {
			bestScreenDist = distToEnemyMid;
			outBest.ped = ped;
			outBest.midWorld = midWorld;
			outBest.midScreen = midGame;
			outBest.aimWorld = boneWorld;
			outBest.screenDistToAim = distToEnemyMid;
			found = true;
		}
	}

	return found;
}

void SilentAim::HookTarget( RwV3D &gun, RwV3D &vec ) {
	ui::Menu *menuUi = ui::Menu::Instance();
	if ( !menuUi || !menuUi->isSilentAimEnabled() ) {
		restoreWallshotPatch();
		hasLockedTarget = false;
		targetPed = nullptr;
		return;
	}

	if ( !isLocalPlayerReady() || curWid == -1 || !weapInfo || playerPool.empty() ) {
		restoreWallshotPatch();
		hasLockedTarget = false;
		targetPed = nullptr;
		return;
	}

	if ( !isFiniteVec3( gun ) || !isFiniteVec3( vec ) ) {
		return;
	}

	const RwV3D rightWrist = LOCAL_PLAYER->getBonePos( BodyPed::Arms::Right::Wrist );
	if ( !isFiniteVec3( rightWrist ) || ( rightWrist - gun ).length() > 1.0f ) {
		return;
	}

	const ui::SilentAimSettings &cfg = menuUi->silentAimSettings();
	TargetCandidate candidate{};
	if ( !findTargetInEnemyFov( gun, cfg, weapInfo->weaponRange, candidate ) ) {
		hasLockedTarget = false;
		targetPed = nullptr;
		restoreWallshotPatch();
		return;
	}

	if ( !rollHitChance( cfg.hitChance ) ) {
		hasLockedTarget = false;
		targetPed = nullptr;
		restoreWallshotPatch();
		return;
	}

	vec = applyRecoilAndSpread( gun, candidate.aimWorld, cfg.hitChance );
	targetPed = candidate.ped;
	posTarget = vec;
	hasLockedTarget = true;
	targetAngle = normalizeAngleRad( LOCAL_PLAYER->matrix->pos.angle( vec ) );

	// Снимаем ограничение стены/машины только на момент подтверждённого выстрела по валидной цели
	// при 100% шансе попадания.
	const bool guaranteeShot = ( std::clamp( cfg.hitChance, 0.0f, 100.0f ) >= 99.999f );
	if ( guaranteeShot ) {
		const bool allowVeh = targetPed && targetPed->isValid() && !targetPed->isActorDead() && !targetPed->isDriving();
		setWallshotPatch( true, allowVeh );
	} else {
		restoreWallshotPatch();
	}
}

void SilentAim::HookTarget1() {
	if ( !hook1 ) return;
	const uintptr_t esp = hook1->reg86( r86::ESP );
	if ( !esp ) return;
	auto &vec = *reinterpret_cast<RwV3D *>( esp + 0x10 );
	auto &gun = *reinterpret_cast<RwV3D *>( esp + 0x2C );
	HookTarget( gun, vec );
}

void SilentAim::HookTarget2() {
	if ( !hook2 ) return;
	const uintptr_t esp = hook2->reg86( r86::ESP );
	if ( !esp ) return;
	auto &vec = *reinterpret_cast<RwV3D *>( esp + 0x10 );
	auto &gun = *reinterpret_cast<RwV3D *>( esp + 0x2C );
	HookTarget( gun, vec );
}

void SilentAim::HookTarget3() {
	if ( !hook3 ) return;
	ui::Menu *menuUi = ui::Menu::Instance();
	if ( !menuUi || !menuUi->isSilentAimEnabled() ) return;
	if ( !isLocalPlayerReady() || curWid == -1 || !weapInfo || playerPool.empty() ) return;

	const uintptr_t esp = hook3->reg86( r86::ESP );
	if ( !esp ) return;
	auto &vec = *reinterpret_cast<RwV3D *>( esp + 0x38 );
	auto &cam = *reinterpret_cast<RwV3D *>( esp + 0x44 );

	if ( !isFiniteVec3( cam ) || !isFiniteVec3( vec ) ) return;

	const RwV3D throat = LOCAL_PLAYER->getBonePos( BodyPed::Head::Throat );
	if ( !isFiniteVec3( throat ) || ( cam - throat ).length() > 1.0f ) return;

	const ui::SilentAimSettings &cfg = menuUi->silentAimSettings();
	TargetCandidate candidate{};
	if ( findTargetInEnemyFov( cam, cfg, weapInfo->weaponRange, candidate ) ) {
		vec = applyRecoilAndSpread( cam, candidate.aimWorld, cfg.hitChance );
		posTarget = vec;
		targetPed = candidate.ped;
		hasLockedTarget = true;
		targetAngle = normalizeAngleRad( LOCAL_PLAYER->matrix->pos.angle( vec ) );
	} else {
		hasLockedTarget = false;
		targetPed = nullptr;
	}
}

void SilentAim::HookRotation() {
	if ( !hookRot1 ) return;
	const uintptr_t esp = hookRot1->reg86( r86::ESP );
	if ( !esp ) return;

	auto *pAngle = reinterpret_cast<float *>( esp + 0x68 );
	if ( !pAngle || !std::isfinite( *pAngle ) ) return;

	originalAngle = *pAngle;

	ui::Menu *menuUi = ui::Menu::Instance();
	if ( !menuUi || !menuUi->isSilentAimEnabled() || !hasLockedTarget ) return;
	if ( !isLocalPlayerReady() || curWid == -1 || !weapInfo ) return;
	if ( !std::isfinite( targetAngle ) ) return;

	*pAngle = normalizeAngleRad( targetAngle );
}

