#include "SilentAim.h"
#include <CGame/CAiming.h>
#include <CGame/CWeapon.h>
#include <d3d9/ImWrapper/ImWrapper.hpp>
#include <imgui.h>
#include <d3d9/d3drender.h>
#include <d3d9/notifications.h>
#include <d3d9/texture.h>


SilentAim::SilentAim() : SRDescent() {


	holdButton = false;
	key1	   = 'Z';
	key2	   = 'X';
	useCombo   = true;
	menuCode   = "SAIM";
	for ( int i = 0; i < 14; ++i ) {
		weapon[i] = nullptr;
		range[i]	   = 100.0f;
		selectedBone[i] = 2;
		targetTime[i]  = 500;
		wallshot[i]	   = false;
		useWeapon[i]   = true;
		shortTarget[i] = false;
		missing[i]	   = 10;
		norecoil[i]	   = false;
		skinRot[i]	   = true;
		smothCam[i]	   = false;
	}
	showNotif = true;
	config = new CFileIni("SilentAim.ini");

	font   = g_class.DirectX->d3d9_CreateFont( "Tahoma", 9 );
	notif  = new SRNotifications( font );
	loadConfig();
	render = g_class.DirectX->d3d9_CreateRender();
	notif->setLimit( 20 );

	playerPool.reserve( 210 );

	wsState			  = false;
	processKey1Change = false;
	processKey2Change = false;
	activate		  = false;
	debugAiming		  = false;
	paid			  = false;
	debugLevel		  = 0;
	targetAngle		  = 0.0f;
	originalAngle	  = 0.0f;

	hook1 = new CCallHook( (void *)0x007406C7, 5, 0, cp_after, sc_all, e_jmp );
	hook2 = new CCallHook( (void *)0x00740B24, 8, 0, cp_after, sc_all, e_jmp );
	hook3 = new CCallHook( (void *)0x0060B819, 5, 0, cp_after, sc_all, e_jmp );
	hook1->enable( this, &SilentAim::HookTarget1 );
	hook2->enable( this, &SilentAim::HookTarget2 );
	hook3->enable( this, &SilentAim::HookTarget3 );

	hookRot1 = new CCallHook( (void *)0x00522C26, 8, 0, cp_after, sc_all, e_jmp );
	// hookRot2 = new CCallHook( (void *)0x0052268B, 6 );
	hookRot1->enable( this, &SilentAim::HookRotation );
	// hookRot2->enable( this, &SilentAim::HookRotation2 );

	aim = new CAiming();
	aim->setSpeedMin( 0.0001 );
	aim->setSpeedMax( 0.05 );
	aim->setRange( 5 );

	initMenu();
	updateCombo();
	g_class.events->addCode( menuCode );

	g_class.events->onMainLoop += [this]() {
		if ( activate && LOCAL_PLAYER && LOCAL_PLAYER->isValid() && !LOCAL_PLAYER->isActorDead() && LOCAL_PLAYER->matrix ) {
			const int rawWeapon = LOCAL_PLAYER->WeaponSlot[LOCAL_PLAYER->weapon_slot].m_Type - 22;
			if ( rawWeapon >= 13 && rawWeapon <= 15 ) curWid = -1;
			else if ( rawWeapon == 16 ) curWid = 13;
			else curWid = rawWeapon;
			if ( curWid < 0 || curWid >= 14 ) curWid = -1;
			weapInfo = ( curWid >= 0 )
				? CWeapon::getWeapon( curWid + 22, LOCAL_PLAYER->getWeaponSkillByType( curWid ) )
				: nullptr;
			if ( !weapInfo ) curWid = -1;

			if ( curWid == 12 ) aim->setCenter( 320.0, 224.0 );
			else aim->resetCenter();

			if ( curWid >= 0 && g_class.events->gameKeyState( SRKeys::GameKeysOnFoot::AimWeapon ) &&
				 ( g_class.events->gameKeyState( SRKeys::GameKeysOnFoot::Fire ) ||
				   ( g_class.events->isKeyDown( key1 ) && holdButton ) ) && smothCam[curWid] &&
				 posTarget != RwV3D( 0, 0, 0 ) && posTarget != RwV3D( 1, 2, 3 ) ) {
				aim->setTarget( posTarget );
			}

			playerPool.clear();
			if ( curWid >= 0 && weapInfo && Pools::peds() ) {
				const int poolCount = std::max( 0, std::min( *(int *)0x550FF2, 210 ) );
				for ( int i = 0; i < poolCount; ++i ) {
					auto ped = Pools::peds()->atIndexForce( i );
					if ( !ped || ped == LOCAL_PLAYER || !ped->isValid() || !ped->matrix ) continue;
					if ( !ped->isOnScreen() || ped->isActorDead() ) continue;
					if ( ( LOCAL_PLAYER->matrix->pos - ped->matrix->pos ).length() > weapInfo->weaponRange ) continue;
					playerPool.push_back( ped );
				}
			}
		}
		else {
			curWid = -1;
			weapInfo = nullptr;
			playerPool.clear();
			lockedTarget = nullptr;
			lockExpiresAt = 0;
			targetPed = nullptr;
			posTarget = RwV3D( 1, 2, 3 );
		}
	};
	g_class.events->onCombo += [this]( std::string combo ) {
		if ( !holdButton || useCombo ) {
			activate ^= true;
			if ( !activate ) {
				lockedTarget = nullptr;
				lockExpiresAt = 0;
				targetPed = nullptr;
				posTarget = RwV3D( 1, 2, 3 );
			}
			if ( showNotif )
				notif->addText( "{00133700}" + std::string( PROJECT_NAME ) +
								( activate ? ": {FF00FF00}Activated" : ": {FFFF0000}Deactivated" ) );
		}
	};
	g_class.events->onCode += [this]( std::string code ) {
		if ( code == menuCode && menu && menu->closable )
			menu->toggle( menu->isHidden() );
	};
	g_class.events->onKeyPressed += [this]( int key ) {
		if ( processKey1Change ) {
			key1			  = key;
			processKey1Change = false;
			updateCombo();
			saveConfig();
		} else if ( processKey2Change ) {
			key2			  = key;
			processKey2Change = false;
			updateCombo();
			saveConfig();
		}
	};
	g_class.events->onKeyDown += [this]( int key ) {
		if ( key == key1 && holdButton && !useCombo ) activate = true;
	};
	g_class.events->onKeyUp += [this]( int key ) {
		if ( key == key1 && holdButton && !useCombo ) {
			activate = false;
			lockedTarget = nullptr;
			lockExpiresAt = 0;
		} else if ( key == VK_LBUTTON && aim ) {
			aim->resetTarget();
		}
	};
	g_class.DirectX->onDraw += [this]() {
		if ( !activate || !menu || !render ) return;
		if ( g_vars.isMenuOpened ) return;
		if ( !LOCAL_PLAYER ) return;
		if ( !LOCAL_PLAYER->isValid() ) return;
		if ( LOCAL_PLAYER->isActorDead() ) return;
		if ( LOCAL_PLAYER->isDriving() ) return;
		if ( menu->isShowed() ||
			 ( activate && debugAiming && g_class.events->gameKeyState( SRKeys::GameKeysOnFoot::AimWeapon ) ) ) {
			auto wid = curWid;
			if ( menu->isShowed() && editingWeapon >= 0 && editingWeapon < 14 ) wid = editingWeapon;
			if ( wid >= 13 && wid <= 15 )
				wid = -1;
			else if ( wid == 16 )
				wid = 13;
			if ( wid < 0 || wid >= 14 || !render ) return;
			auto targetPos = GameScreenToWindowScreen( 339.1f, 179.1f );
			if ( SUCCEEDED( render->Begin( D3DPT_TRIANGLEFAN ) ) ) {
				auto sz = ( range[wid] / 640.0f * SCREEN_X );
				render->D3DColor( 0x40000000 );
				render->D3DVertex2f( targetPos.fX, targetPos.fY );
				for ( int i = 60; i >= 0; i-- ) {
					float r = ( 6.28318 ) / 60 * i;
					render->D3DVertex2f( targetPos.fX + ( -sin( r ) * sz ), targetPos.fY + ( -cos( r ) * sz ) );
				}
				render->End();
			}
			if ( debugAiming ) {
				if ( posTarget != RwV3D( 0, 0, 0 ) && posTarget != RwV3D( 1, 2, 3 ) ) {
					auto spos = ConvertGlobalXYZToWindowScreenXY( posTarget );
					render->D3DLine( targetPos.fX, targetPos.fY, spos.fX, spos.fY, 0xFFFFFFFF );
				} else if ( paid || debugLevel > 0 ) {
					if ( font )
						font->Print( targetPos.fX, targetPos.fY, eCdWhite,
									 "No aiming ped on target process\n"
									 "Bullet now can be redirected when you shooted" );
				}
			}
			if ( !paid || debugLevel == 0 ) return;
			for ( auto &ped : playerPool ) { // debugLevel > 0
				if ( !ped || !ped->isValid() || !ped->matrix ) continue;
				auto spos = ConvertGlobalXYZToWindowScreenXY( ped->matrix->pos );
				auto str  = SRString::format<char>( "%08X", (size_t)ped );
				if ( font ) {
					spos.fX -= font->DrawLength( str ) / 2;
					spos.fY -= font->DrawHeight();
				}
				if ( font ) font->Print( spos.fX, spos.fY, eCdWhite, str );
			}
		}
	};

	securityAlert = new ImMenu( "Security alert!" );
	securityAlert->flags |= ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize |
							ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove;
	securityAlert->onHide += [this]() {
		if ( menu && menu->isHidden() && g_class.cursor ) g_class.cursor->hideCursor();
		securityShowed = true;
	};
	auto coloredText = ImTextColored::fromFormatedString(
		"ENG: Take care of your security!\n{FFA000}We detected redistribution this AIM with stealer on "
		"{FF0000}YouTube{FFA000}!\n{FFA000}If you did not download this AIM from {A0A0FF}blast.hk{FFA000}, "
		"your security may be at risk!\n \n{FF6060}Remember: This AIM distributed as {FF0000}single "
		"{FF6060}asi-file!\n \n \n "
		u8"RUS: Подомайте о своей безопасности!\n{FFA000}Мы обнаружили распространение этого аима вместе со "
		u8"стилером на {FF0000}YouTube{FFA000}!\n{FFA000}Если вы скачали данный АИМ не с "
		u8"{A0A0FF}blast.hk{FFA000}, Ваша безопасность под угрозой!\n \n{FF6060}Запомните: Этот АИМ "
		u8"распространяется в виде {FF0000}одного {FF6060}asi-файла!\n \n \n ",
		eCdRed );
	for ( auto &ct : coloredText ) securityAlert->chields.push_back( ct );
	auto btnClose = new ImButton( "Ok, close it" );
	btnClose->onClick += [this]() { securityAlert->hide(); };
	securityAlert->chields.push_back( btnClose );
	g_class.DirectX->onImGuiDraw += [this]() {
		auto size = securityAlert->size();
		securityAlert->setPos(
			{ ( g_class.params->BackBufferWidth - size.x ) / 2, ( g_class.params->BackBufferHeight - size.y ) / 2 } );
	};
}

SilentAim::~SilentAim() {
	// Release owned objects defensively; constructor may have exited part-way through.
	if ( aim ) { delete aim; aim = nullptr; }
	if ( g_class.DirectX ) {
		if ( font ) g_class.DirectX->d3d9_ReleaseFont( font );
		if ( render ) g_class.DirectX->d3d9_ReleaseRender( render );
	}
	font = nullptr;
	render = nullptr;
	if ( config ) saveConfig();
	delete config; config = nullptr;
	delete notif; notif = nullptr;
	for ( int i = 0; i < 14; ++i ) {
		if ( weapon[i] ) {
			for ( auto item : weapon[i]->chields ) delete item;
			delete weapon[i];
		}
	}
	if ( bodyMenu ) {
		for ( auto item : bodyMenu->chields ) delete item;
		delete bodyMenu;
		bodyMenu = nullptr;
	}
	if ( menu ) {
		for ( auto item : menu->chields ) delete item;
		delete menu;
		menu = nullptr;
	}
	if ( securityAlert ) { delete securityAlert; securityAlert = nullptr; }
	if ( hook1 ) { delete hook1; hook1 = nullptr; }
	if ( hook2 ) { delete hook2; hook2 = nullptr; }
	if ( hook3 ) { delete hook3; hook3 = nullptr; }
	if ( hookRot1 ) { delete hookRot1; hookRot1 = nullptr; }
	// delete hookRot2;
}

void SilentAim::HookTarget( RwV3D &gun, RwV3D &vec ) {
	if ( curWid < 0 || curWid >= 14 ) return;
	if ( !activate || !useWeapon[curWid] ) return;
	if ( !LOCAL_PLAYER ) return;
	if ( !LOCAL_PLAYER->isValid() ) return;
	if ( !LOCAL_PLAYER->matrix ) return;
	auto myarm = LOCAL_PLAYER->getBonePos( BodyPed::Arms::Right::Wrist );
	if ( ( myarm - gun ).length() > 1.0f ) return;

	bool rewrite = false;
	if ( activate && curWid != -1 && useWeapon[curWid] && weapInfo && !playerPool.empty() ) {
		// Не стрелять по игроку, если мешает стена или машина, а wallshot выключен
		if ( IsLineOfSightClear( gun, posTarget, true, true, false, true, true, false, false ) || wallshot[curWid] ) {
			// Если цели нет, то ищем ее
			if ( posTarget == RwV3D( 1, 2, 3 ) ) {
				rewrite = FindTarget( gun, vec, weapInfo->weaponRange );
			} else if ( LOCAL_PLAYER ) { // Если с игроком все хорошо, то перенаправляем пули в него
				if ( LOCAL_PLAYER->isValid() ) {
					if ( !LOCAL_PLAYER->isActorDead() ) {
						if ( LOCAL_PLAYER->TargetedPed ) {
							if ( LOCAL_PLAYER->TargetedPed->isValid() ) {
								vec		  = posTarget;
								targetPed = LOCAL_PLAYER->TargetedPed;
								rewrite	  = true;
							}
						}
					}
				}
			}
			// АИМ активирован, есть куда стрелять, но игрока с треугольником нет
			if ( posTarget != RwV3D( 1, 2, 3 ) && !rewrite ) {
				vec		= posTarget;
				rewrite = true;
			}
		}
	}

	bool recoilState = norecoil[curWid] ||
					   ( targetPed && targetPed->isValid() && !targetPed->isActorDead() && targetPed->isDriving() );
	if ( rewrite && !recoilState ) {
		auto step	  = 4.5f / weapInfo->weaponRange;
		auto dist	  = ( vec - gun ).length();
		auto N		  = weapInfo->fAccuracy / ( 6.0f - ( dist * step ) );
		auto missProb = rand() / ( RAND_MAX / 100 );
		if ( missProb < missing[curWid] ) N *= 6.0f;
		auto M = -N;

		vec.fX += M + ( rand() / ( RAND_MAX / ( N - M ) ) );
		vec.fY += M + ( rand() / ( RAND_MAX / ( N - M ) ) );
		vec.fZ += M + ( rand() / ( RAND_MAX / ( N - M ) ) );
	}

	if ( !wsState && wallshot[curWid] && rewrite ) {
		memsafe::write( (void *)0x00740701, false );
		memsafe::write( (void *)0x00740703, false );
		memsafe::write( (void *)0x00740709, false );
		memsafe::write( (void *)0x0074B749, false );
		memsafe::write( (void *)0x0074B74B, false );
		memsafe::write( (void *)0x0074B751, false );
		// Если игрок под прицелом не в машине, то включаем прострел еще и машин
		if ( targetPed && targetPed->isValid() && !targetPed->isActorDead() && !targetPed->isDriving() ) {
			memsafe::write( (void *)0x00740707, false );
			memsafe::write( (void *)0x0074B74F, false );
		}
		wsState = true;
	} else if ( wsState && !rewrite ) {
		memsafe::write( (void *)0x00740701, true );
		memsafe::write( (void *)0x00740703, true );
		memsafe::write( (void *)0x00740707, true );
		memsafe::write( (void *)0x00740709, true );
		memsafe::write( (void *)0x0074B749, true );
		memsafe::write( (void *)0x0074B74B, true );
		memsafe::write( (void *)0x0074B74F, true );
		memsafe::write( (void *)0x0074B751, true );
		wsState = false;
	}

	// Время последнего выстрела
	lastShot = GetTickCount();

	// Сбрасываем координаты для стрельбы в режим поиска
	posTarget = RwV3D( 1, 2, 3 );
	targetPed = nullptr;
}

void SilentAim::HookTarget1() {
	if ( !hook1 ) return;
	auto  esp = hook1->reg86( r86::ESP );
	auto &vec = *(RwV3D *)( esp + 0x10 );
	auto &gun = *(RwV3D *)( esp + 0x2C );
	HookTarget( gun, vec );
}

void SilentAim::HookTarget2() {
	if ( !hook2 ) return;
	auto  esp = hook2->reg86( r86::ESP );
	auto &vec = *(RwV3D *)( esp + 0x10 );
	auto &gun = *(RwV3D *)( esp + 0x2C );
	HookTarget( gun, vec );
}

void SilentAim::HookTarget3() {
	if ( !hook3 || curWid < 0 || curWid >= 14 ) return;
	if ( !activate || !useWeapon[curWid] || !weapInfo || playerPool.empty() ) return;

	auto  esp = hook3->reg86( r86::ESP );
	auto &vec = *(RwV3D *)( esp + 0x38 );
	auto &cam = *(RwV3D *)( esp + 0x44 );

	if ( !LOCAL_PLAYER ) return;
	if ( !LOCAL_PLAYER->isValid() ) return;
	if ( !LOCAL_PLAYER->matrix ) return;
	auto mythroat = LOCAL_PLAYER->getBonePos( BodyPed::Head::Throat );
	if ( ( cam - mythroat ).length() > 1.0f ) return;


	if ( FindTarget( cam, vec, ( shortTarget[curWid] ? weapInfo->targetRange : weapInfo->weaponRange ) ) ) {
		posTarget = vec; // Устанавливаем координаты для хука пуль, что бы не искать все еще раз
		if ( !LOCAL_PLAYER ) return;
		if ( !LOCAL_PLAYER->matrix ) return;
		targetAngle = LOCAL_PLAYER->matrix->pos.angle( vec );
	} else {
		posTarget	= RwV3D( 1, 2, 3 );
		targetAngle = originalAngle;
	}
}

void SilentAim::HookRotation() {
	if ( !hookRot1 ) return;
	auto pAngle	  = (float *)( hookRot1->reg86( r86::ESP ) + 0x68 );
	originalAngle = *pAngle;

	if ( curWid < 0 || curWid >= 14 ) return;
	if ( !activate || !useWeapon[curWid] || !skinRot[curWid] || range[curWid] <= 25.0f || !weapInfo ) return;

	*pAngle = targetAngle;
}

void SilentAim::HookRotation2() {
	if ( curWid < 0 || curWid >= 14 ) return;
	if ( !activate || !useWeapon[curWid] || !skinRot[curWid] || range[curWid] <= 25.0f || !weapInfo ) return;

	*(float *)0x008CC530 = targetAngle - 1.5707964;
}

bool SilentAim::FindTarget( RwV3D &cam, RwV3D &vec, float maxDist ) {
	// Если игрок в состоянии сам попасть, то не помогаем ему
	/*if ( LOCAL_PLAYER && LOCAL_PLAYER->TargetedPed &&
		 !IsLineOfSightClear( cam, vec, false, false, true, false, false, false, false ) )
		return true;*/

	if ( !activate || curWid < 0 || curWid >= 14 || playerPool.empty() ) return false;

	if ( !LOCAL_PLAYER ) return false;
	if ( !LOCAL_PLAYER->matrix ) return false;

	float maxRange = range[curWid];
	CPed *target = nullptr, *ped = nullptr;

	// Проверяет, что заданная координата находится в определенном от игрока угле
	auto inFov = [this]( const RwV3D &pos, const float &fov ) {
		auto angle = LOCAL_PLAYER->matrix->pos.angle( pos );
		auto pi	   = acos( -1.0f );
		if ( angle > pi ) angle = -pi + ( angle - pi );
		if ( angle < -pi ) angle = pi - ( angle + pi );
		float delta[2]{ 0.0f };
		if ( angle > originalAngle ) {
			delta[0] = angle - originalAngle;
			delta[1] = originalAngle - angle + 2 * pi;
		} else {
			delta[0] = originalAngle - angle;
			delta[1] = angle - originalAngle + 2 * pi;
		}
		auto r = ( ( delta[0] > delta[1] ) ? delta[1] : delta[0] );
		//		notif->addText( std::string::sprintf( "|%.2f - %.2f| = min(%.2f, %.2f) = %.2f", originalAngle,
		// angle, 										   delta[0], delta[1], r ) );
		if ( r > fov ) return false;
		return true;
	};

	// Проверяет, что указанные координаты входят в заданный радиус, и если это так, то сужает его, что бы
	// в дальнейшем не искать координаты расположенные дальше. В ходе проверки учитывает препятствия, если
	// не включен wallshot
	const auto checkPos = [this, inFov, &cam, &maxRange, &target, &maxDist]( CPed *ped, const RwV3D &pos, RwV3D &vec,
																			 const float &fov = 1.57 ) {
		auto dist = ( pos - cam ).length();
		if ( dist <= maxDist /*&& inFov( pos, fov )*/ ) {
			auto len = ( RwV2D( 339.1f, 179.1f ) - ConvertGlobalXYZToGameScreenXY( pos ) ).length();
			if ( len <= maxRange ) {
				if ( IsLineOfSightClear( cam, pos, true, !ped->isDriving(), false, true, false, false, false ) ||
					 wallshot[curWid] ) {
					maxRange = len;
					vec		 = pos;
					if ( ped ) {
						target = ped;
						if ( debugAiming && paid && debugLevel > 3 )
							notif->addText( SRString::format<char>( "\t{00FF00}CANDIDAT %08X", (size_t)ped ) );
					}
				}
			} else if ( debugAiming && paid && debugLevel > 4 )
				notif->addText( SRString::format<char>( "\t{FF0000}%.1f, %.1f, %.1f not in range (%.1f > %.1f)", pos.fX,
														pos.fY, pos.fZ, len, maxRange ) );
		} else if ( debugAiming && paid && debugLevel > 5 )
			notif->addText( SRString::format<char>( "\t{FF0000}%.1f, %.1f, %.1f so far (%.1f > %.1f)", pos.fX, pos.fY,
													pos.fZ, dist, maxDist ) );
	};

	// Проверяем только выбранную в Body Selector кость.
	const auto findAvailablePart = [this, &checkPos]( CPed *ped, RwV3D &vec, const float &fov = 1.57 ) {
		RwV3D old;
		if ( debugAiming && paid && debugLevel > 2 ) old = vec;
		if ( ped && ped->isValid() && ped->matrix && !ped->isDriving() )
			checkPos( ped, getSelectedBonePos( ped, selectedBone[curWid] ), vec, fov );
		if ( debugAiming && paid && debugLevel > 2 && old != vec && showNotif )
			notif->addText( "\tselected body part" );
	};

	// Закрепление выбранного персонажа. Пока удерживается прицел/огонь либо не истёк
	// короткий интервал после выстрела, сначала проверяем прежнюю цель, а не выбираем новую.
	bool holdTarget = false;
	const DWORD now = GetTickCount();
	const bool aimHeld = g_class.events->gameKeyState( SRKeys::GameKeysOnFoot::AimWeapon );
	const bool fireHeld = g_class.events->gameKeyState( SRKeys::GameKeysOnFoot::Fire );
	const bool keepLock = aimHeld || fireHeld || ( lockedTarget && now < lockExpiresAt );
	if ( keepLock ) {
		if ( !lockedTarget && LOCAL_PLAYER->TargetedPed )
			lockedTarget = LOCAL_PLAYER->TargetedPed;
		target = lockedTarget;
		if ( target && target != LOCAL_PLAYER && target->isValid() && target->isOnScreen() &&
			 !target->isActorDead() && target->matrix ) {
			auto pos = target->matrix->pos;
			findAvailablePart( target, pos );
			if ( ( pos - cam ).length() <= maxDist ) {
				auto len = ( ConvertGlobalXYZToGameScreenXY( pos ) - RwV2D( 339.1f, 179.1f ) ).length();
				if ( len <= maxRange ) {
					if ( debugAiming && paid && debugLevel > 1 && showNotif )
						notif->addText( SRString::format<char>( "Locked target %08X", (size_t)target ) );
					vec = pos;
					holdTarget = true;
				} else {
					lockedTarget = nullptr;
				}
			} else {
				lockedTarget = nullptr;
			}
		} else {
			lockedTarget = nullptr;
		}
	}

	if ( !holdTarget ) {
		// Обходит игроков в пуле, если игрок  существует, не локальный и на экране, то выполняется ряд
		// проверок по костям, с целью нахождения ближайшей к прицелу
		target = nullptr;
		for ( auto &ped : playerPool ) {
			if ( !ped || !ped->isValid() || !ped->matrix ) continue;
			if ( debugAiming && paid && debugLevel > 2 && showNotif )
				notif->addText( SRString::format<char>( "TRY %08X", (size_t)ped ) );
			findAvailablePart( ped, vec );
		}
	}

	if ( skinRot[curWid] && !target && targetPed && targetPed->isValid() && targetPed->isOnScreen() ) {
		if ( !targetPed->isActorDead() && targetPed->matrix ) {
			target	 = targetPed;
			auto pos = target->matrix->pos;
			findAvailablePart( target, pos );
			if ( ( pos - cam ).length() <= maxDist + 1.0f ) {
				auto pos2d	= ConvertGlobalXYZToGameScreenXY( pos );
				auto len	= ( RwV2D( 339.1f, 179.1f ) - pos2d ).length();
				auto mRange = range[curWid];
				if ( pos2d.fX > 339.1f ) mRange += 38.2f;
				if ( len <= mRange && originalAngle != targetAngle )
					vec = pos;
				else
					target = nullptr;
			} else
				target = nullptr;
		}
	}

	// Передаем найденного игрока в последующие функции и запоминаем его как закреплённую цель.
	targetPed = target;
	if ( target && target->isValid() && !target->isActorDead() ) {
		lockedTarget = target;
		lockExpiresAt = GetTickCount() + (DWORD)( targetTime[curWid] > 0 ? targetTime[curWid] : 0 );
	} else if ( !holdTarget ) {
		lockedTarget = nullptr;
		lockExpiresAt = 0;
	}

	if ( target ) {
		// Конечная точка всегда соответствует выбранной кости; HeadShot удалён.
		if ( !target->isDriving() ) {
			auto selectedPos = getSelectedBonePos( target, selectedBone[curWid] );
			if ( IsLineOfSightClear( cam, selectedPos, true, true, false, true, true, false, false ) || wallshot[curWid] )
				vec = selectedPos;
		}

		if ( debugAiming && paid && debugLevel > 1 && showNotif )
			notif->addText( SRString::format<char>( "{FFFF00}AIM %08X", (size_t)target ) );
		return true;
	}
	return false;
}

const char *SilentAim::getBoneLabel( int selection ) {
	static const char *labels[] = { "Head / Face", "Neck", "Chest", "Abdomen", "Pelvis", "Left arm", "Right arm", "Left leg", "Right leg" };
	if ( selection < 0 || selection >= 9 ) selection = 2;
	return labels[selection];
}

RwV3D SilentAim::getSelectedBonePos( CPed *ped, int selection ) const {
	if ( !ped ) return RwV3D( 0, 0, 0 );
	switch ( selection ) {
	case 0: return ped->getBonePos( BodyPed::Head::Face );
	case 1: return ped->getBonePos( BodyPed::Head::Throat );
	case 2: return ped->getBonePos( BodyPed::Torso::Chest );
	case 3: return ped->getBonePos( BodyPed::Torso::Venter );
	case 4: return ped->getBonePos( BodyPed::Torso::Groin );
	case 5: return ped->getBonePos( BodyPed::Arms::Left::Elbow );
	case 6: return ped->getBonePos( BodyPed::Arms::Right::Elbow );
	case 7: return ped->getBonePos( BodyPed::Legs::Left::Knee );
	case 8: return ped->getBonePos( BodyPed::Legs::Right::Knee );
	default: return ped->getBonePos( BodyPed::Torso::Chest );
	}
}

void SilentAim::loadConfig() {
	if ( !config ) return;
	// General settings
	key1 = config->init<int>( "General/key1", key1 );
	key2 = config->init<int>( "General/key2", key2 );
	useCombo = config->init<int>( "General/useCombo", useCombo ? 1 : 0 ) != 0;
	holdButton = config->init<int>( "General/holdButton", holdButton ? 1 : 0 ) != 0;
	showNotif = config->init<int>( "General/showNotif", showNotif ? 1 : 0 ) != 0;
	debugAiming = config->init<int>( "General/debugAiming", debugAiming ? 1 : 0 ) != 0;
	debugLevel = config->init<int>( "General/debugLevel", debugLevel );
	const int notifX = config->init<int>( "General/notifX", notif ? notif->position().x : 0 );
	const int notifY = config->init<int>( "General/notifY", notif ? notif->position().y : 0 );	
	if ( notif ) notif->setPosition( { notifX, notifY } );
	if ( chngKey1 ) chngKey1->text = "Key " + SRKeys::getKey( key1 );
	if ( chngKey2 ) chngKey2->text = "Key " + SRKeys::getKey( key2 );
	for ( int i = 0; i < 14; ++i ) {
		const auto section = std::string("Weapon") + std::to_string(i + 22) + "/";
		range[i] = config->init<float>( section + "range", range[i] );
		if ( !std::isfinite( range[i] ) ) range[i] = 100.0f;
		range[i] = std::max( 2.0f, std::min( range[i], 400.0f ) );
		targetTime[i] = config->init<int>( section + "targetTime", targetTime[i] );
		targetTime[i] = std::max( 0, std::min( targetTime[i], 5000 ) );
		selectedBone[i] = config->init<int>( section + "selectedBone", selectedBone[i] );
		if ( selectedBone[i] < 0 || selectedBone[i] > 8 ) selectedBone[i] = 2;
		wallshot[i] = config->init<int>( section + "wallshot", wallshot[i] ? 1 : 0 ) != 0;
		useWeapon[i] = config->init<int>( section + "useWeapon", useWeapon[i] ? 1 : 0 ) != 0;
		shortTarget[i] = config->init<int>( section + "shortTarget", shortTarget[i] ? 1 : 0 ) != 0;
		missing[i] = config->init<int>( section + "missing", missing[i] );
		missing[i] = std::max( 0, std::min( missing[i], 100 ) );
		norecoil[i] = config->init<int>( section + "norecoil", norecoil[i] ? 1 : 0 ) != 0;
		skinRot[i] = config->init<int>( section + "skinRot", skinRot[i] ? 1 : 0 ) != 0;
		smothCam[i] = config->init<int>( section + "smothCam", smothCam[i] ? 1 : 0 ) != 0;
	}
	config->sync();
}

void SilentAim::saveConfig() {
	if ( !config ) return;
	config->write<int>( "General/key1", key1 );
	config->write<int>( "General/key2", key2 );
	config->write<int>( "General/useCombo", useCombo ? 1 : 0 );
	config->write<int>( "General/holdButton", holdButton ? 1 : 0 );
	config->write<int>( "General/showNotif", showNotif ? 1 : 0 );
	config->write<int>( "General/debugAiming", debugAiming ? 1 : 0 );
	config->write<int>( "General/debugLevel", debugLevel );
	if ( notif ) {
		config->write<int>( "General/notifX", notif->position().x );
		config->write<int>( "General/notifY", notif->position().y );
	}
	for ( int i = 0; i < 14; ++i ) {
		const auto section = std::string("Weapon") + std::to_string(i + 22) + "/";
		config->write<float>( section + "range", range[i] );
		config->write<int>( section + "targetTime", targetTime[i] );
		config->write<int>( section + "selectedBone", selectedBone[i] );
		config->write<int>( section + "wallshot", wallshot[i] ? 1 : 0 );
		config->write<int>( section + "useWeapon", useWeapon[i] ? 1 : 0 );
		config->write<int>( section + "shortTarget", shortTarget[i] ? 1 : 0 );
		config->write<int>( section + "missing", missing[i] );
		config->write<int>( section + "norecoil", norecoil[i] ? 1 : 0 );
		config->write<int>( section + "skinRot", skinRot[i] ? 1 : 0 );
		config->write<int>( section + "smothCam", smothCam[i] ? 1 : 0 );
	}
	config->sync();
}

void SilentAim::initMenu() {
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().LogFilename = nullptr;
    ImGui::StyleColorsDark();

    menu = new ImMenu("##SilentAimController");
    menu->flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                  ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings;
    menu->setPos(ImVec2(-2000.0f, -2000.0f));
    menu->setSize(ImVec2(1.0f, 1.0f));

    if ( LOCAL_PLAYER && LOCAL_PLAYER->isValid() ) {
        const int current = LOCAL_PLAYER->WeaponSlot[LOCAL_PLAYER->weapon_slot].m_Type - 22;
        editingWeapon = (current >= 0 && current < 14) ? current : 2;
    } else {
        editingWeapon = 2;
    }

    menu->onShow += [this]() {
        if ( g_class.cursor ) g_class.cursor->showCursor();
        if ( LOCAL_PLAYER && LOCAL_PLAYER->isValid() ) {
            const int current = LOCAL_PLAYER->WeaponSlot[LOCAL_PLAYER->weapon_slot].m_Type - 22;
            if ( current >= 0 && current < 14 ) editingWeapon = current;
        }
    };
    menu->onHide += [this]() {
        saveConfig();
        if ( g_class.cursor ) g_class.cursor->hideCursor();
    };

    static const char *weaponNames[14] = {
        "Пистолет", "Глушитель", "Desert Eagle", "Дробовик", "Обрез", "Боевой дробовик",
        "Узи", "MP5", "AK-47", "M4", "Tec-9", "Винтовка", "Снайперская", "Тяжёлое оружие"
    };
    static const char *boneNames[9] = {
        "Голова", "Шея", "Грудь", "Живот", "Таз", "Левая рука", "Правая рука", "Левая нога", "Правая нога"
    };
    static const char *pageNames[4] = { "Главная", "Скелет CJ", "Оружие", "Настройки" };
    static int activePage = 0;

    g_class.DirectX->onImGuiDraw += [this]() {
        if ( !menu || !menu->isShowed() ) return;

        bool opened = true;
        ImGui::SetNextWindowSize(ImVec2(920.0f, 610.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(80.0f, 55.0f), ImGuiCond_FirstUseEver);

        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.035f, 0.035f, 0.045f, 0.97f));
        ImGui::PushStyleColor(ImGuiCol_ChildWindowBg, ImVec4(0.065f, 0.065f, 0.080f, 0.96f));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.24f, 0.10f, 0.42f, 0.95f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.40f, 0.18f, 0.68f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.52f, 0.25f, 0.82f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0.68f, 0.40f, 1.0f, 1.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildWindowRounding, 7.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(9.0f, 8.0f));

        if ( ImGui::Begin("Silent Aim  |  RADMIR CRMP", &opened,
                          ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize) ) {
            ImGui::TextColored(ImVec4(0.70f, 0.43f, 1.0f, 1.0f), "SILENT AIM");
            ImGui::SameLine();
            ImGui::TextDisabled("Настройки проекта");
            ImGui::Separator();

            ImGui::BeginChild("##sidebar", ImVec2(155.0f, 0.0f), true);
            for ( int i = 0; i < 4; ++i ) {
                if ( ImGui::Selectable(pageNames[i], activePage == i, 0, ImVec2(135.0f, 34.0f)) )
                    activePage = i;
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::TextDisabled("Состояние");
            ImGui::TextColored(activate ? ImVec4(0.25f, 0.85f, 0.45f, 1.0f) : ImVec4(0.85f, 0.55f, 0.25f, 1.0f),
                               activate ? "● Активен" : "● Выключен");
            ImGui::EndChild();
            ImGui::SameLine();

            ImGui::BeginChild("##content", ImVec2(0.0f, 0.0f), false);
            if ( activePage == 0 ) {
                ImGui::Text("Основные функции");
                ImGui::Separator();
                ImGui::Checkbox("Включить Silent Aim", &activate);
                ImGui::Checkbox("Режим удержания клавиши", &holdButton);
                ImGui::TextDisabled("Закрепление цели работает автоматически при удержании прицела/огня.");
                ImGui::Checkbox("Показывать уведомления", &showNotif);
                ImGui::Spacing();
                ImGui::Text("Активация");
                ImGui::Checkbox("Использовать комбинацию клавиш", &useCombo);
                ImGui::Text("Клавиша 1: %s", SRKeys::getKey(key1).c_str());
                ImGui::SameLine();
                if ( ImGui::Button(processKey1Change ? "Нажмите клавишу##k1" : "Изменить##k1") )
                    processKey1Change = true;
                if ( useCombo ) {
                    ImGui::Text("Клавиша 2: %s", SRKeys::getKey(key2).c_str());
                    ImGui::SameLine();
                    if ( ImGui::Button(processKey2Change ? "Нажмите клавишу##k2" : "Изменить##k2") )
                        processKey2Change = true;
                }
                ImGui::Spacing();
                ImGui::Text("Текущая конфигурация оружия");
                ImGui::Combo("Оружие", &editingWeapon, weaponNames, 14);
                if ( editingWeapon < 0 ) editingWeapon = 0;
                if ( editingWeapon > 13 ) editingWeapon = 13;
                ImGui::SliderFloat("Дальность", &range[editingWeapon], 2.0f, 400.0f, "%.1f м");
                ImGui::SliderInt("Время удержания", &targetTime[editingWeapon], 0, 5000, "%d мс");
                if ( selectedBone[editingWeapon] < 0 || selectedBone[editingWeapon] >= 9 ) selectedBone[editingWeapon] = 2;
                ImGui::Text("Выбранная кость: %s", boneNames[selectedBone[editingWeapon]]);
                if ( ImGui::Button("Открыть селектор костей") ) activePage = 1;
            }
            else if ( activePage == 1 ) {
                ImGui::Text("Селектор костей CJ");
                ImGui::Separator();
                ImGui::Combo("Оружие", &editingWeapon, weaponNames, 14);
                if ( editingWeapon < 0 ) editingWeapon = 0;
                if ( editingWeapon > 13 ) editingWeapon = 13;
                ImGui::Text("Выбери точку на схеме или в списке:");

                ImVec2 origin = ImGui::GetCursorScreenPos();
                ImDrawList *draw = ImGui::GetWindowDrawList();
                const float cx = origin.x + 115.0f;
                const float top = origin.y + 22.0f;
                const ImU32 bodyCol = IM_COL32(175, 175, 190, 255);
                const ImU32 jointCol = IM_COL32(135, 85, 205, 255);
                const ImU32 selectedCol = IM_COL32(190, 115, 255, 255);
                // Простая схема силуэта с отмеченными суставами.
                draw->AddCircle(ImVec2(cx, top + 18), 13.0f, bodyCol, 20, 3.0f);
                draw->AddLine(ImVec2(cx, top + 31), ImVec2(cx, top + 112), bodyCol, 7.0f);
                draw->AddLine(ImVec2(cx - 39, top + 53), ImVec2(cx + 39, top + 53), bodyCol, 6.0f);
                draw->AddLine(ImVec2(cx - 39, top + 53), ImVec2(cx - 52, top + 104), bodyCol, 5.0f);
                draw->AddLine(ImVec2(cx + 39, top + 53), ImVec2(cx + 52, top + 104), bodyCol, 5.0f);
                draw->AddLine(ImVec2(cx, top + 112), ImVec2(cx - 25, top + 190), bodyCol, 6.0f);
                draw->AddLine(ImVec2(cx, top + 112), ImVec2(cx + 25, top + 190), bodyCol, 6.0f);
                const ImVec2 joints[9] = {
                    ImVec2(cx, top + 18), ImVec2(cx, top + 34), ImVec2(cx, top + 63),
                    ImVec2(cx, top + 92), ImVec2(cx, top + 112), ImVec2(cx - 39, top + 53),
                    ImVec2(cx + 39, top + 53), ImVec2(cx - 25, top + 190), ImVec2(cx + 25, top + 190)
                };
                for ( int b = 0; b < 9; ++b ) {
                    const ImU32 c = ( selectedBone[editingWeapon] == b ) ? selectedCol : jointCol;
                    draw->AddCircleFilled(joints[b], 7.0f, c, 16);
                    draw->AddCircle(joints[b], 9.0f, IM_COL32(220, 190, 255, 220), 16, 1.5f);
                }
                ImGui::Dummy(ImVec2(245.0f, 220.0f));
                ImGui::SameLine();
                ImGui::BeginGroup();
                for ( int b = 0; b < 9; ++b ) {
                    if ( ImGui::Selectable(boneNames[b], selectedBone[editingWeapon] == b, 0, ImVec2(180.0f, 25.0f)) )
                        selectedBone[editingWeapon] = b;
                }
                ImGui::EndGroup();
                ImGui::Spacing();
                if ( selectedBone[editingWeapon] < 0 || selectedBone[editingWeapon] >= 9 ) selectedBone[editingWeapon] = 2;
                ImGui::Text("Выбрано: %s", boneNames[selectedBone[editingWeapon]]);
            }
            else if ( activePage == 2 ) {
                ImGui::Text("Настройки оружия");
                ImGui::Separator();
                ImGui::Combo("Оружие", &editingWeapon, weaponNames, 14);
                if ( editingWeapon < 0 ) editingWeapon = 0;
                if ( editingWeapon > 13 ) editingWeapon = 13;
                ImGui::Checkbox("Использовать для этого оружия", &useWeapon[editingWeapon]);
                ImGui::SliderFloat("Дальность", &range[editingWeapon], 2.0f, 400.0f, "%.1f м");
                ImGui::SliderInt("Время удержания", &targetTime[editingWeapon], 0, 5000, "%d мс");
                ImGui::SliderInt("Вероятность отклонения", &missing[editingWeapon], 0, 100, "%d%%");
                ImGui::Checkbox("WallShot", &wallshot[editingWeapon]);
                ImGui::Checkbox("Короткая цель", &shortTarget[editingWeapon]);
                ImGui::Checkbox("Поворот модели", &skinRot[editingWeapon]);
                ImGui::Checkbox("Плавный поворот камеры", &smothCam[editingWeapon]);
                ImGui::Checkbox("No recoil / No spread", &norecoil[editingWeapon]);
                if ( selectedBone[editingWeapon] < 0 || selectedBone[editingWeapon] >= 9 ) selectedBone[editingWeapon] = 2;
                ImGui::Text("Кость: %s", boneNames[selectedBone[editingWeapon]]);
                if ( ImGui::Button("Выбрать кость") ) activePage = 1;
                ImGui::SameLine();
                if ( ImGui::Button("Скопировать настройки на всё оружие") ) {
                    for ( int i = 0; i < 14; ++i ) {
                        if ( i == editingWeapon ) continue;
                        range[i] = range[editingWeapon];
                        targetTime[i] = targetTime[editingWeapon];
                        selectedBone[i] = selectedBone[editingWeapon];
                        wallshot[i] = wallshot[editingWeapon];
                        useWeapon[i] = useWeapon[editingWeapon];
                        shortTarget[i] = shortTarget[editingWeapon];
                        missing[i] = missing[editingWeapon];
                        norecoil[i] = norecoil[editingWeapon];
                        skinRot[i] = skinRot[editingWeapon];
                        smothCam[i] = smothCam[editingWeapon];
                    }
                }
            }
            else {
                ImGui::Text("Настройки и диагностика");
                ImGui::Separator();
                ImGui::Checkbox("Показывать уведомления", &showNotif);
                ImGui::Checkbox("Отладочная информация", &debugAiming);
                ImGui::SliderInt("Уровень диагностики", &debugLevel, 0, 6);
                ImGui::TextDisabled("Версия меню: 1.0  |  RADMIR CRMP");
                ImGui::TextDisabled("Изменения применяются сразу.");
            }
            ImGui::EndChild();
        }
        ImGui::End();

        ImGui::PopStyleVar(4);
        ImGui::PopStyleColor(6);
        if ( !opened ) menu->hide();
    };
}

void SilentAim::updateCombo() {
	if ( useCombo )
		g_class.events->addCombo( { key1, key2 }, "activate" );
	else
		g_class.events->addCombo( { key1 }, "activate" );
}
