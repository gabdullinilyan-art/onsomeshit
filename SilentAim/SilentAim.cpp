#include "SilentAim.h"
#include <CGame/CAiming.h>
#include <CGame/CWeapon.h>
#include <d3d9/ImWrapper/ImWrapper.hpp>
#include <imgui.h>
#include <d3d9/d3drender.h>
#include <d3d9/notifications.h>
#include <d3d9/texture.h>
#include <algorithm>
#include <cfloat>
#include <cstring>
#include "d3d9/imgui/examples/imgui_impl_dx9.h"
#include <d3d9.h>
#include "CJTexture.h"

// ---- Скелет CJ. ID костей GTA:SA (ePedBones). Старый BodyPed::Head::Throat=4 на деле UPPERTORSO,
// Torso::Chest=3 на деле SPINE1 — отсюда были «сломанные» кости. Здесь ID заданы явно.
enum PedBoneId : int {
	PB_PELVIS = 2, PB_SPINE = 3, PB_UPPERTORSO = 4, PB_NECK = 5, PB_HEAD = 8,
	PB_R_SHOULDER = 22, PB_R_ELBOW = 23, PB_R_WRIST = 24,
	PB_L_SHOULDER = 32, PB_L_ELBOW = 33, PB_L_WRIST = 34,
	PB_L_HIP = 41, PB_L_KNEE = 42, PB_L_ANKLE = 43,
	PB_R_HIP = 51, PB_R_KNEE = 52, PB_R_ANKLE = 53,
};
struct BoneDef {
	const char *name;
	int			id;
	float		x, y; // позиция маркера в пикселях картинки CJ (базовое пространство CJ_BASE_W x CJ_BASE_H, вид спереди)
};
static const BoneDef kBones[] = {
	{ u8"Голова", PB_HEAD, 62, 27 },
	{ u8"Шея", PB_NECK, 60, 41 },
	{ u8"Живот", PB_SPINE, 56, 112 },
	{ u8"Левая рука", PB_L_ELBOW, 94, 112 },
	{ u8"Правая рука", PB_R_ELBOW, 16, 112 },
	{ u8"Левая нога", PB_L_KNEE, 70, 240 },
	{ u8"Правая нога", PB_R_KNEE, 31, 240 },
};
static constexpr int	 BONE_COUNT		  = (int)( sizeof( kBones ) / sizeof( kBones[0] ) );
static constexpr unsigned BONE_MASK_ALL	  = ( 1u << BONE_COUNT ) - 1u;
static constexpr unsigned BONE_MASK_DEFAULT = 1u << 2; // Живот
static int popBits( unsigned m ) { int n = 0; for ( ; m; m &= m - 1 ) ++n; return n; }

// ---- Текстура CJ: декодируем встроенную палитру+RLE в D3DPOOL_MANAGED (переживает Reset устройства).
static IDirect3DTexture9 *g_cjTex	= nullptr;
static bool				  g_cjTried = false;
static std::vector<unsigned char> b64dec( const char *s ) {
	static signed char T[256];
	static bool		   init = false;
	if ( !init ) {
		std::memset( T, -1, sizeof( T ) );
		const char *al = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
		for ( int i = 0; i < 64; ++i ) T[(unsigned char)al[i]] = (signed char)i;
		init = true;
	}
	std::vector<unsigned char> out;
	unsigned acc = 0;
	int		 bits = 0;
	for ( ; *s; ++s ) {
		const signed char v = T[(unsigned char)*s];
		if ( v < 0 ) continue;
		acc = ( acc << 6 ) | (unsigned)v;
		bits += 6;
		if ( bits >= 8 ) {
			bits -= 8;
			out.push_back( (unsigned char)( ( acc >> bits ) & 0xFF ) );
		}
	}
	return out;
}

// ---- Шрифт с кириллицей для ImGui. Дефолтный ProggyClean глифов кириллицы не имеет — меню показывало «?».
// base/ клонируется при сборке, поэтому шрифт грузим здесь. Берём системный: Tahoma/Arial/Segoe UI.
static void ensureCyrillicFont() {
	static bool done = false;
	if ( done ) return;
	done = true;
	ImGuiIO &io = ImGui::GetIO();
	char	 win[MAX_PATH] = {};
	if ( !GetWindowsDirectoryA( win, MAX_PATH ) ) return;
	static const char *names[] = { "tahoma.ttf", "arial.ttf", "segoeui.ttf", "verdana.ttf" };
	for ( const char *n : names ) {
		const std::string path = std::string( win ) + "\\Fonts\\" + n;
		if ( GetFileAttributesA( path.c_str() ) == INVALID_FILE_ATTRIBUTES ) continue;
		const bool wasBuilt = io.Fonts->IsBuilt();
		ImFont *f = io.Fonts->AddFontFromFileTTF( path.c_str(), 15.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic() );
		if ( !f ) continue;
		io.FontDefault = f;
		if ( wasBuilt ) { // атлас уже был собран с дефолтным шрифтом — пересоздаём текстуру
			io.Fonts->TexID = nullptr;
			io.Fonts->ClearTexData();
			ImGui_ImplDX9_InvalidateDeviceObjects();
		}
		return;
	}
}
static IDirect3DTexture9 *cjGetTexture() {
	if ( g_cjTex || g_cjTried ) return g_cjTex;
	g_cjTried = true; // одна попытка: при ошибке меню работает без картинки
	if ( !g_class.DirectX ) return nullptr;
	IDirect3DDevice9 *dev = g_class.DirectX->d3d9_device();
	if ( !dev ) return nullptr;
	const auto pal = b64dec( CJ_PAL_B64 );
	const auto rle = b64dec( CJ_RLE_B64 );
	if ( pal.size() < 256 * 3 ) return nullptr;
	IDirect3DTexture9 *tex = nullptr;
	if ( FAILED( dev->CreateTexture( CJ_W, CJ_H, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr ) ) || !tex ) return nullptr;
	D3DLOCKED_RECT lr;
	if ( FAILED( tex->LockRect( 0, &lr, nullptr, 0 ) ) ) { tex->Release(); return nullptr; }
	int px = 0;
	const int total = CJ_W * CJ_H;
	for ( size_t i = 0; i + 1 < rle.size() && px < total; i += 2 ) {
		const int n = rle[i], idx = rle[i + 1];
		const DWORD col = ( idx && (size_t)idx * 3 + 2 < pal.size() ) ? ( 0xFF000000u | ( (DWORD)pal[idx * 3] << 16 ) | ( (DWORD)pal[idx * 3 + 1] << 8 ) | pal[idx * 3 + 2] ) : 0u;
		for ( int k = 0; k < n && px < total; ++k, ++px )
			( (DWORD *)( (unsigned char *)lr.pBits + ( px / CJ_W ) * lr.Pitch ) )[px % CJ_W] = col;
	}
	for ( int y = 0; y < CJ_H; ++y ) {
		for ( int x = 0; x < CJ_W; ++x ) {
			DWORD *p = (DWORD *)( (unsigned char *)lr.pBits + y * lr.Pitch ) + x;
			if ( *p >> 24 ) continue;
			for ( int dy = -1; dy <= 1; ++dy ) {
				for ( int dx = -1; dx <= 1; ++dx ) {
					const int nx = x + dx, ny = y + dy;
					if ( nx < 0 || ny < 0 || nx >= CJ_W || ny >= CJ_H ) continue;
					const DWORD q = ( (DWORD *)( (unsigned char *)lr.pBits + ny * lr.Pitch ) )[nx];
					if ( q >> 24 ) { *p = q & 0x00FFFFFFu; dx = dy = 2; }
				}
			}
		}
	}
	tex->UnlockRect( 0 );
	g_cjTex = tex;
	return g_cjTex;
}


SilentAim::SilentAim() : SRDescent() {
	ensureCyrillicFont();


	holdButton = false;
	key1	   = 'Z';
	key2	   = 'X';
	useCombo   = true;
	menuCode   = "SAIM";
	for ( int i = 0; i < 14; ++i ) {
		weapon[i] = nullptr;
		range[i]	   = 100.0f;
		boneMask[i] = BONE_MASK_DEFAULT;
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

			// Acquire the same FOV/bone target while the aim key is held, not only
			// when the bullet hook runs. This keeps the red FOV ring and shot
			// redirection on one target and one selected-bone mask.
			const bool aimHeld = g_class.events->gameKeyState( SRKeys::GameKeysOnFoot::AimWeapon );
			if ( activate && aimHeld && curWid >= 0 && useWeapon[curWid] && weapInfo ) {
				RwV3D aimOrigin = LOCAL_PLAYER->getBonePos( BodyPed::Head::Throat );
				RwV3D selectedPos( 0.0f, 0.0f, 0.0f );
				if ( !playerPool.empty() && FindTarget( aimOrigin, selectedPos, weapInfo->weaponRange ) ) {
					posTarget = selectedPos;
				} else {
					targetPed = nullptr;
					lockedTarget = nullptr;
					lockExpiresAt = 0;
					posTarget = RwV3D( 1.0f, 2.0f, 3.0f );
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
	g_class.DirectX->onDraw += [this]() { // красная окружность FOV (тонкая линия, как в референсе)
		if ( !activate || !showFov || !menu || !render ) return;
		if ( g_vars.isMenuOpened ) return;
		if ( !LOCAL_PLAYER || !LOCAL_PLAYER->isValid() || LOCAL_PLAYER->isActorDead() || LOCAL_PLAYER->isDriving() ) return;
		auto wid = curWid;
		if ( menu->isShowed() && editingWeapon >= 0 && editingWeapon < 14 ) wid = editingWeapon;
		if ( wid >= 13 && wid <= 15 )
			wid = -1;
		else if ( wid == 16 )
			wid = 13;
		if ( wid < 0 || wid >= 14 || !useWeapon[wid] ) return;
		// По умолчанию FOV остаётся в центре прицела. После захвата цели при
		// удержании прицела круг визуально переносится на выбранную кость цели.
		auto center = GameScreenToWindowScreen( 339.1f, 179.1f );
		const bool aiming = g_class.events->gameKeyState( SRKeys::GameKeysOnFoot::AimWeapon );
		if ( fovFollowTarget && aiming ) {
			CPed *visualTarget = targetPed;

			if ( visualTarget && visualTarget != LOCAL_PLAYER && visualTarget->isValid() &&
				 !visualTarget->isActorDead() && visualTarget->isOnScreen() && visualTarget->matrix ) {
				RwV3D visualPos( 0.0f, 0.0f, 0.0f );
				if ( visualTarget == targetPed && posTarget != RwV3D( 0, 0, 0 ) &&
					 posTarget != RwV3D( 1, 2, 3 ) ) {
					visualPos = posTarget;
				} else {
					const unsigned mask = boneMask[wid] ? boneMask[wid] : BONE_MASK_DEFAULT;
					for ( int b = 0; b < BONE_COUNT; ++b ) {
						if ( mask & ( 1u << b ) ) {
							visualPos = visualTarget->getBonePos( (byte)kBones[b].id );
							if ( visualPos != RwV3D( 0, 0, 0 ) ) break;
						}
					}
					if ( visualPos == RwV3D( 0, 0, 0 ) ) visualPos = visualTarget->matrix->pos;
				}
				center = ConvertGlobalXYZToWindowScreenXY( visualPos );
			}
		}
		const float sz	  = range[wid] / 640.0f * SCREEN_X;
		if ( SUCCEEDED( render->Begin( D3DPT_LINESTRIP ) ) ) {
			render->D3DColor( 0xFFFF2828 );
			for ( int i = 0; i <= 90; ++i ) {
				const float r = 6.28318f / 90.0f * i;
				render->D3DVertex2f( center.fX - sin( r ) * sz, center.fY - cos( r ) * sz );
			}
			render->End();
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
	if ( g_cjTex ) { g_cjTex->Release(); g_cjTex = nullptr; }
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
	CPed *target = nullptr;

	// Лучшая кость из выбранных (маска) для данного педа: ближайшая к прицелу на экране, в пределах
	// дальности, видимая (или wallshot). fov — радиус на экране; для удерживаемой цели он снят.
	const unsigned mask = boneMask[curWid] ? boneMask[curWid] : BONE_MASK_DEFAULT;
	const auto evalPed = [&]( CPed *p, float maxD, float fov, RwV3D &outPos, float &outLen ) -> bool {
		if ( !p || !p->isValid() || !p->matrix || p->isDriving() ) return false;
		bool found = false;
		float best = fov;
		for ( int b = 0; b < BONE_COUNT; ++b ) {
			if ( !( mask & ( 1u << b ) ) ) continue;
			const RwV3D pos = p->getBonePos( (byte)kBones[b].id );
			if ( pos == RwV3D( 0, 0, 0 ) ) continue;
			if ( ( pos - cam ).length() > maxD ) continue;
			const float len = ( RwV2D( 339.1f, 179.1f ) - ConvertGlobalXYZToGameScreenXY( pos ) ).length();
			if ( len > best ) continue;
			if ( !IsLineOfSightClear( cam, pos, true, true, false, true, false, false, false ) && !wallshot[curWid] ) continue;
			best   = len;
			outPos = pos;
			outLen = len;
			found  = true;
		}
		return found;
	};

	// Таргет-лок: выбранный персонаж удерживается, пока зажат прицел/огонь (или не истекло время
	// удержания). При включённом targetLock FOV для него не проверяется — цель «прилипает» и остаётся
	// на ближайшей из выбранных костей, даже если вышла за круг FOV.
	bool holdTarget = false;
	const DWORD now = GetTickCount();
	const bool aimHeld = g_class.events->gameKeyState( SRKeys::GameKeysOnFoot::AimWeapon );
	const bool fireHeld = g_class.events->gameKeyState( SRKeys::GameKeysOnFoot::Fire );
	// Лок вне FOV действует ограниченное время (lockDuration мс с момента захвата), потом цель держится только внутри FOV.
	const bool lockActive = targetLock && lockedTarget && ( now - lockStart ) < (DWORD)lockDuration;
	const bool keepLock = aimHeld || fireHeld || ( lockedTarget && now < lockExpiresAt );
	if ( keepLock ) {
		if ( !lockedTarget && LOCAL_PLAYER->TargetedPed ) {
			lockedTarget = LOCAL_PLAYER->TargetedPed;
			lockStart	 = now;
		}
		target = lockedTarget;
		// Указатель должен быть в актуальном пуле (на экране, жив, в дальности оружия) — защита от устаревшего CPed*.
		const bool inPool = target && std::find( playerPool.begin(), playerPool.end(), target ) != playerPool.end();
		if ( inPool && target != LOCAL_PLAYER && target->isValid() && !target->isActorDead() && target->matrix ) {
			RwV3D pos = target->matrix->pos;
			float len = 0.0f;
			bool  ok  = false;
			if ( target->isDriving() ) {
				len = ( ConvertGlobalXYZToGameScreenXY( pos ) - RwV2D( 339.1f, 179.1f ) ).length();
				ok	= ( pos - cam ).length() <= maxDist && ( lockActive || len <= maxRange );
			} else {
				ok = evalPed( target, maxDist, lockActive ? FLT_MAX : maxRange, pos, len );
			}
			if ( ok ) {
				if ( debugAiming && paid && debugLevel > 1 && showNotif )
					notif->addText( SRString::format<char>( "Locked target %08X", (size_t)target ) );
				vec			  = pos;
				holdTarget	  = true;
				lockExpiresAt = now + (DWORD)( targetTime[curWid] > 0 ? targetTime[curWid] : 0 );
			} else if ( lockActive && ( aimHeld || fireHeld ) ) {
				// Цель закрыта препятствием/вне дальности кости — не переключаемся на другого, ждём.
				target = nullptr;
				return false;
			} else {
				lockedTarget = nullptr;
			}
		} else {
			lockedTarget = nullptr;
		}
	}

	if ( !holdTarget ) {
		// Обход пула: берём пед, у которого ближайшая к прицелу выбранная кость внутри FOV.
		target = nullptr;
		for ( auto &ped : playerPool ) {
			if ( !ped || !ped->isValid() || !ped->matrix ) continue;
			if ( debugAiming && paid && debugLevel > 2 && showNotif )
				notif->addText( SRString::format<char>( "TRY %08X", (size_t)ped ) );
			RwV3D pos;
			float len = 0.0f;
			if ( evalPed( ped, maxDist, maxRange, pos, len ) ) {
				maxRange = len;
				vec		 = pos;
				target	 = ped;
			}
		}
	}

	if ( skinRot[curWid] && !target && targetPed && targetPed->isValid() && targetPed->isOnScreen() ) {
		if ( !targetPed->isActorDead() && targetPed->matrix ) {
			RwV3D pos;
			float len = 0.0f;
			if ( evalPed( targetPed, maxDist + 1.0f, FLT_MAX, pos, len ) ) {
				auto pos2d	= ConvertGlobalXYZToGameScreenXY( pos );
				auto mRange = range[curWid];
				if ( pos2d.fX > 339.1f ) mRange += 38.2f;
				if ( len <= mRange && originalAngle != targetAngle ) {
					target = targetPed;
					vec	   = pos;
				}
			}
		}
	}

	// Передаем найденного игрока в последующие функции и запоминаем его как закреплённую цель.
	targetPed = target;
	if ( target && target->isValid() && !target->isActorDead() ) {
		if ( target != lockedTarget ) lockStart = GetTickCount();
		lockedTarget  = target;
		lockExpiresAt = GetTickCount() + (DWORD)( targetTime[curWid] > 0 ? targetTime[curWid] : 0 );
	} else if ( !holdTarget ) {
		lockedTarget  = nullptr;
		lockExpiresAt = 0;
	}

	if ( target ) {
		if ( debugAiming && paid && debugLevel > 1 && showNotif )
			notif->addText( SRString::format<char>( "{FFFF00}AIM %08X", (size_t)target ) );
		return true;
	}
	return false;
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
	fovFollowTarget = config->init<int>( "General/fovFollowTarget", fovFollowTarget ? 1 : 0 ) != 0;
	showFov = config->init<int>( "General/showFov", showFov ? 1 : 0 ) != 0;
	targetLock = config->init<int>( "General/targetLock", targetLock ? 1 : 0 ) != 0;
	lockDuration = config->init<int>( "General/lockDuration", lockDuration );
	lockDuration = std::max( 200, std::min( lockDuration, 10000 ) );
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
			boneMask[i] = (unsigned)config->init<int>( section + "boneMask", (int)boneMask[i] ) & BONE_MASK_ALL;
			if ( !boneMask[i] ) boneMask[i] = BONE_MASK_DEFAULT;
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
	config->write<int>( "General/fovFollowTarget", fovFollowTarget ? 1 : 0 );
	config->write<int>( "General/showFov", showFov ? 1 : 0 );
	config->write<int>( "General/targetLock", targetLock ? 1 : 0 );
	config->write<int>( "General/lockDuration", std::max( 200, std::min( lockDuration, 10000 ) ) );
	config->write<int>( "General/debugLevel", debugLevel );
	if ( notif ) {
		config->write<int>( "General/notifX", notif->position().x );
		config->write<int>( "General/notifY", notif->position().y );
	}
	for ( int i = 0; i < 14; ++i ) {
		const auto section = std::string("Weapon") + std::to_string(i + 22) + "/";
		config->write<float>( section + "range", range[i] );
		config->write<int>( section + "targetTime", targetTime[i] );
		config->write<int>( section + "boneMask", (int)boneMask[i] );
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
        u8"9mm", u8"Silenced 9mm", u8"Desert Eagle", u8"Shotgun",
        u8"Sawed-off", u8"Combat Shotgun", u8"Micro SMG", u8"MP5",
        u8"AK-47", u8"M4", u8"Tec-9", u8"Rifle", u8"Sniper Rifle", u8"Heavy"
    };

    g_class.DirectX->onImGuiDraw += [this]() {
        if ( !menu || !menu->isShowed() ) return;

        bool opened = true;
        const float t = (float)ImGui::GetTime();
        const float pulse = 0.5f + 0.5f * sinf(t * 2.0f);
        const float fade = 0.94f + 0.06f * sinf(t * 1.35f);

        ImGui::SetNextWindowSize(ImVec2(1120.0f, 680.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(55.0f, 35.0f), ImGuiCond_FirstUseEver);

        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.025f, 0.028f, 0.035f, 0.985f));
        ImGui::PushStyleColor(ImGuiCol_ChildWindowBg, ImVec4(0.045f, 0.050f, 0.062f, 0.98f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.12f, 0.16f, 0.20f, 0.85f));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.075f, 0.095f, 0.12f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.10f, 0.22f, 0.25f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.12f, 0.34f, 0.36f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0.28f, 0.82f, 0.72f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.28f, 0.72f, 0.68f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0.40f, 0.92f, 0.82f, 1.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 15.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildWindowRounding, 12.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 14.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(9.0f, 8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, fade);

        ImGui::Begin("##SAMain", &opened,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

        // Header
        ImGui::BeginChild("##header", ImVec2(0.0f, 82.0f), true);
        ImGui::TextColored(ImVec4(0.93f, 0.96f, 0.98f, 1.0f), u8"Welcome back");
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.32f, 0.82f, 0.75f, 1.0f), u8"Silent Aim");
        ImGui::TextDisabled(u8"Настройка оружия и визуального выбора костей");
        ImGui::SameLine(ImGui::GetWindowWidth() - 205.0f);
        ImGui::TextColored(activate ? ImVec4(0.28f, 0.88f, 0.62f, 1.0f)
                                    : ImVec4(0.80f, 0.62f, 0.34f, 1.0f),
                           activate ? u8"● ACTIVE" : u8"● DISABLED");
        ImGui::EndChild();

        // Main layout: slim navigation, CJ selector, per-weapon settings.
        ImGui::BeginChild("##layout", ImVec2(0.0f, 0.0f), false);
        ImGui::BeginChild("##leftnav", ImVec2(205.0f, 0.0f), true);
        ImGui::TextColored(ImVec4(0.55f, 0.68f, 0.72f, 1.0f), u8"⌂  HOME");
        ImGui::Separator();
        ImGui::TextDisabled(u8"ОРУЖИЕ SAMP");

        for ( int i = 0; i < 14; ++i ) {
            ImGui::PushID(i);
            const bool selected = editingWeapon == i;
            if ( selected ) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.27f + 0.04f * pulse, 0.29f + 0.05f * pulse, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.13f, 0.38f, 0.37f, 1.0f));
            }
            const std::string label = std::to_string(i + 22) + "  " + weaponNames[i];
            if ( ImGui::Button(label.c_str(), ImVec2(-1.0f, 31.0f)) ) editingWeapon = i;
            if ( selected ) ImGui::PopStyleColor(2);
            ImGui::PopID();
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Checkbox(u8"Включить Silent Aim", &activate);
        ImGui::Checkbox(u8"Показывать FOV", &showFov);
        ImGui::Checkbox(u8"FOV следует за целью", &fovFollowTarget);
        ImGui::EndChild();

        ImGui::SameLine();
        ImGui::BeginChild("##cjpanel", ImVec2(390.0f, 0.0f), true);
        ImGui::Text(u8"Персонаж CJ");
        ImGui::TextDisabled(u8"Нажимай на маркеры костей, чтобы выбрать их");
        ImGui::Separator();

        unsigned &mask = boneMask[editingWeapon];
        mask &= BONE_MASK_ALL;
        if ( !mask ) mask = BONE_MASK_DEFAULT;

        const ImVec2 origin = ImGui::GetCursorScreenPos();
        ImDrawList *draw = ImGui::GetWindowDrawList();
        const float S = 1.05f;
        const float x0 = ( 340.0f - CJ_BASE_W * S ) * 0.5f;
        const float y0 = 5.0f;
        auto P = [&]( float x, float y ) {
            return ImVec2( origin.x + x0 + x * S, origin.y + y0 + y * S );
        };

        // Soft animated halo behind CJ.
        const ImVec2 haloA = P( 0.0f, 0.0f );
        const ImVec2 haloB = P( (float)CJ_BASE_W, (float)CJ_BASE_H );
        draw->AddRectFilled(ImVec2(haloA.x - 10.0f, haloA.y - 7.0f),
                            ImVec2(haloB.x + 10.0f, haloB.y + 7.0f),
                            IM_COL32(20, 45, 49, 95), 12.0f);
        if ( IDirect3DTexture9 *tex = cjGetTexture() ) {
            draw->AddImage((ImTextureID)tex, P(0.0f, 0.0f),
                           P((float)CJ_BASE_W, (float)CJ_BASE_H));
        } else {
            draw->AddRectFilled(P(0.0f, 0.0f), P((float)CJ_BASE_W, (float)CJ_BASE_H),
                                IM_COL32(28, 34, 42, 220), 8.0f);
            draw->AddText(P(8.0f, 8.0f), IM_COL32(235, 110, 110, 255), "CJ texture unavailable");
        }

        for ( int b = 0; b < BONE_COUNT; ++b ) {
            const bool on = ( mask & ( 1u << b ) ) != 0;
            const ImVec2 c = P(kBones[b].x, kBones[b].y);
            ImGui::SetCursorScreenPos(ImVec2(c.x - 11.0f, c.y - 11.0f));
            ImGui::PushID(100 + b);
            if ( ImGui::InvisibleButton("##bone", ImVec2(22.0f, 22.0f)) ) {
                const unsigned next = mask ^ (1u << b);
                if ( next ) mask = next;
            }
            const bool hovered = ImGui::IsItemHovered();
            ImGui::PopID();

            const float r = hovered ? 9.5f : 7.0f;
            const ImU32 fill = on ? IM_COL32(65, 220, 190, 245)
                                  : IM_COL32(18, 26, 32, 235);
            draw->AddCircleFilled(c, r + (hovered ? 2.0f : 0.0f), IM_COL32(4, 8, 12, 210), 16);
            draw->AddCircleFilled(c, r, fill, 16);
            draw->AddCircle(c, r + 1.0f, IM_COL32(180, 235, 228, 230), 16, 1.2f);
            if ( hovered ) ImGui::SetTooltip("%s", kBones[b].name);
        }

        ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + CJ_BASE_H * S + 18.0f));
        ImGui::Text(u8"Выбрано костей: %d / %d", popBits(mask), BONE_COUNT);
        if ( ImGui::Button(u8"Все кости") ) mask = BONE_MASK_ALL;
        ImGui::SameLine();
        if ( ImGui::Button(u8"Сбросить") ) mask = BONE_MASK_DEFAULT;
        ImGui::SameLine();
        if ( ImGui::Button(u8"На всё оружие") ) {
            for ( int i = 0; i < 14; ++i ) boneMask[i] = mask;
        }
        ImGui::EndChild();

        ImGui::SameLine();
        ImGui::BeginChild("##weaponsettings", ImVec2(0.0f, 0.0f), true);
        ImGui::Text(u8"Настройки оружия");
        ImGui::TextColored(ImVec4(0.34f, 0.84f, 0.77f, 1.0f), "%s", weaponNames[editingWeapon]);
        ImGui::Separator();
        ImGui::Checkbox(u8"Использовать для этого оружия", &useWeapon[editingWeapon]);
        ImGui::SliderFloat(u8"FOV / Радиус", &range[editingWeapon], 2.0f, 400.0f, u8"%.1f");
        ImGui::SliderInt(u8"Время удержания", &targetTime[editingWeapon], 0, 5000, u8"%d мс");
        ImGui::SliderInt(u8"Вероятность отклонения", &missing[editingWeapon], 0, 100, "%d%%");
        ImGui::Separator();
        ImGui::Checkbox(u8"WallShot", &wallshot[editingWeapon]);
        ImGui::Checkbox(u8"Короткая цель", &shortTarget[editingWeapon]);
        ImGui::Checkbox(u8"Поворот модели", &skinRot[editingWeapon]);
        ImGui::Checkbox(u8"Плавный поворот камеры", &smothCam[editingWeapon]);
        ImGui::Checkbox(u8"No recoil / No spread", &norecoil[editingWeapon]);
        ImGui::Separator();
        ImGui::Checkbox(u8"Режим удержания клавиши", &holdButton);
        if ( ImGui::Checkbox(u8"Использовать комбинацию клавиш", &useCombo) ) updateCombo();
        ImGui::Text(u8"Клавиша 1: %s", SRKeys::getKey(key1).c_str());
        ImGui::SameLine();
        if ( ImGui::Button(processKey1Change ? u8"Нажми..." : u8"Изменить##key1") )
            processKey1Change = true;
        if ( useCombo ) {
            ImGui::Text(u8"Клавиша 2: %s", SRKeys::getKey(key2).c_str());
            ImGui::SameLine();
            if ( ImGui::Button(processKey2Change ? u8"Нажми..." : u8"Изменить##key2") )
                processKey2Change = true;
        }
        ImGui::Separator();
        ImGui::Checkbox(u8"Показывать уведомления", &showNotif);
        ImGui::Checkbox(u8"Отладочная информация", &debugAiming);
        ImGui::Checkbox(u8"Удерживать выбранную цель", &targetLock);
        if ( targetLock ) ImGui::SliderInt(u8"Длительность лока", &lockDuration, 200, 10000, u8"%d мс");

        ImGui::Spacing();
        ImGui::TextDisabled(u8"Настройки сохраняются при закрытии меню");
        ImGui::EndChild();
        ImGui::EndChild(); // layout
        ImGui::End();

        ImGui::PopStyleVar(6);
        ImGui::PopStyleColor(9);
        if ( !opened ) menu->hide();
    };
}

void SilentAim::updateCombo() {
	if ( useCombo )
		g_class.events->addCombo( { key1, key2 }, "activate" );
	else
		g_class.events->addCombo( { key1 }, "activate" );
}
