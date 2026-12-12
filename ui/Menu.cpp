#include "Menu.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX // иначе макросы min/max из windows.h ломают std::min/std::max
#endif
#include <windows.h>
#endif

#include <imgui_internal.h>

#include "Anim.h"
#include "Widgets.h"

namespace ui {

Menu *Menu::self = nullptr;

Menu *Menu::Instance() {
	if ( !self ) self = new Menu();
	return self;
}

void Menu::DeleteInstance() {
	delete self;
	self = nullptr;
}

Menu::Menu() {
	registerDefaultFeatures();
}

Menu::~Menu() { applyCursor( false ); }

static bool fileExists( const std::string &path ) {
	std::ifstream f( path, std::ios::binary );
	return f.good();
}

static ImVec2 lerp2( ImVec2 a, ImVec2 b, float t ) { return ImVec2( anim::lerp( a.x, b.x, t ), anim::lerp( a.y, b.y, t ) ); }

void Menu::setup( const char *fontPath ) {
	if ( _ready ) return;
	ImGuiIO &io		= ImGui::GetIO();
	io.IniFilename	= nullptr; // не писать imgui.ini в каталог игры
	io.LogFilename	= nullptr;

	std::string path;
	if ( fontPath ) path = fontPath;
#ifdef _WIN32
	else {
		char dir[MAX_PATH] = {};
		const UINT n	   = GetWindowsDirectoryA( dir, MAX_PATH );
		if ( n > 0 && n < MAX_PATH ) path = std::string( dir ) + "\\Fonts\\segoeui.ttf";
	}
#endif

	Fonts &f		= fonts();
	ImFontAtlas *a	= io.Fonts;
	f.cyrillic		= false;
	// AddFontFromFileTTF в этой версии ImGui делает assert на отсутствующем файле — проверяем сами
	if ( !path.empty() && fileExists( path ) ) {
		const ImWchar *ranges = a->GetGlyphRangesCyrillic();
		f.body				  = a->AddFontFromFileTTF( path.c_str(), f.bodyPx, nullptr, ranges );
		f.small				  = a->AddFontFromFileTTF( path.c_str(), f.smallPx, nullptr, ranges );
		f.title				  = a->AddFontFromFileTTF( path.c_str(), f.titlePx, nullptr, ranges );
		f.large				  = a->AddFontFromFileTTF( path.c_str(), f.largePx, nullptr, ranges );
		f.cyrillic			  = f.body && f.small && f.title && f.large;
	}
	if ( !f.cyrillic ) {
		ImFont *d = a->AddFontDefault();
		f.body = f.small = f.title = f.large = d;
	}

	ImGui::StyleColorsDark();
	ImGuiStyle &st		 = ImGui::GetStyle();
	st.WindowBorderSize	 = 0.0f;
	st.ChildBorderSize	 = 0.0f;
	st.PopupBorderSize	 = 0.0f;
	st.FrameBorderSize	 = 0.0f;
	st.WindowPadding	 = ImVec2( 0, 0 );
	st.WindowRounding	 = 0.0f;
	st.WindowMinSize	 = ImVec2( 8, 8 );
	st.ItemSpacing		 = ImVec2( 0, 8 );
	st.ScrollbarSize	 = 6.0f;
	st.ScrollbarRounding = 3.0f;

	ImVec4 *c					  = st.Colors;
	c[ImGuiCol_Text]			  = col::text();
	c[ImGuiCol_WindowBg]		  = ImVec4( 0, 0, 0, 0 );
	c[ImGuiCol_ChildBg]			  = ImVec4( 0, 0, 0, 0 );
	c[ImGuiCol_ScrollbarBg]		  = ImVec4( 0, 0, 0, 0 );
	c[ImGuiCol_ScrollbarGrab]	  = col::white( 0.18f );
	c[ImGuiCol_ScrollbarGrabHovered] = col::white( 0.32f );
	c[ImGuiCol_ScrollbarGrabActive]  = col::white( 0.50f );

	_scaleWanted = scale();
	_animWanted	 = animSpeed();
	_ready		 = true;
}

void Menu::registerDefaultFeatures() {
	if ( _silentAimFeature ) return;
	Feature &sa = addFeature(
		L( "Silent Aim", "Silent Aim" ),
		L( "Круг FOV вокруг середины противника, выбор костей и шанс попадания", "Enemy-center FOV circle, bone selection and hit chance" ),
		[this]() { drawSilentAimOptions(); } );
	_silentAimFeature = &sa;
}

void Menu::drawSilentAimOptions() {
	w::Section( L( "ПАРАМЕТРЫ FOV И ШАНСА", "FOV AND HIT CHANCE" ) );
	w::SliderFloat(
		L( "Радиус FOV (на противнике)", "FOV radius (on enemy)" ),
		&_silentAimSettings.fovRadius,
		5.0f,
		300.0f,
		"%.0f px" );
	w::SliderFloat(
		L( "Шанс попадания", "Hit chance" ),
		&_silentAimSettings.hitChance,
		0.0f,
		100.0f,
		"%.0f%%" );
	w::Toggle(
		L( "Рисовать круг FOV на целях", "Draw FOV circles on targets" ),
		L( "Отображает рабочий круг вокруг середины противника", "Draws the active circle around each enemy center" ),
		&_silentAimSettings.drawFov );

	w::Section( L( "КОСТИ (МНОЖЕСТВЕННЫЙ ВЫБОР)", "BONES (MULTI-SELECT)" ) );
	w::Toggle( L( "Голова", "Head" ), nullptr, &_silentAimSettings.bones[Bone_Head] );
	w::Toggle( L( "Шея", "Neck" ), nullptr, &_silentAimSettings.bones[Bone_Neck] );
	w::Toggle( L( "Живот", "Stomach" ), nullptr, &_silentAimSettings.bones[Bone_Stomach] );
	w::Toggle( L( "Левая рука", "Left arm" ), nullptr, &_silentAimSettings.bones[Bone_LeftArm] );
	w::Toggle( L( "Правая рука", "Right arm" ), nullptr, &_silentAimSettings.bones[Bone_RightArm] );
	w::Toggle( L( "Левая нога", "Left leg" ), nullptr, &_silentAimSettings.bones[Bone_LeftLeg] );
	w::Toggle( L( "Правая нога", "Right leg" ), nullptr, &_silentAimSettings.bones[Bone_RightLeg] );

	ImGui::Dummy( ImVec2( 1.0f, 6.0f * scale() ) );
}

Feature &Menu::addFeature( std::string name, std::string description, std::function<void()> options ) {
	_features.emplace_back();
	Feature &f	  = _features.back();
	f.name		  = std::move( name );
	f.description = std::move( description );
	f.drawOptions = std::move( options );
	return f;
}

void Menu::addTab( std::string name, std::function<void()> draw ) {
	_customTabs.push_back( Tab{ std::move( name ), std::move( draw ) } );
}

void Menu::applyCursor( bool wanted ) {
	if ( wanted == _cursorShown ) return;
	_cursorShown = wanted;
	if ( _cursorHandler ) _cursorHandler( wanted );
}

const char *Menu::tabName( int index ) const {
	if ( index <= 0 ) return L( "Функции", "Features" );
	if ( index - 1 < int( _customTabs.size() ) ) return _customTabs[index - 1].name.c_str();
	return L( "Настройки", "Settings" );
}

void Menu::render() {
	if ( !_ready ) return;
	ImGuiIO &io = ImGui::GetIO();
	if ( io.DisplaySize.x < 64.0f || io.DisplaySize.y < 64.0f ) return;
	const float dt = anim::sanitizeDt( io.DeltaTime );

	// отложенные настройки применяются между кадрами и не во время перетаскивания ползунка
	_animWanted = std::min( std::max( _animWanted, 0.5f ), 2.0f );
	animSpeed() = _animWanted;
	_scaleWanted = std::min( std::max( _scaleWanted, 0.8f ), 1.5f );
	if ( !io.MouseDown[0] && std::fabs( _scaleWanted - scale() ) > 0.001f ) {
		scale() = _scaleWanted;
		w::ResetState();
		_hlY = -1.0f;
	}
	const float S = scale();

	const anim::IntroTimes times;
	const bool keyPressed = !io.WantTextInput && ImGui::IsKeyPressed( kToggleKey, false );

	if ( !_introDone ) {
		if ( _open ) _introT += dt;
		const bool inWelcome = _introT >= times.expandEnd() && _introT < times.settleStart();
		if ( inWelcome && ( keyPressed || io.MouseClicked[0] ) ) _introT = times.settleStart(); // пропуск приветствия
		if ( _introT >= times.end() ) {
			_introT	   = times.end();
			_introDone = true;
		}
	} else if ( keyPressed ) {
		_open = !_open;
	}

	_openT = anim::approach( _openT, _open ? 1.0f : 0.0f, 12.0f * animSpeed(), dt );
	if ( !_open && _openT < 0.004f ) {
		_openT = 0.0f;
		applyCursor( false );
		return;
	}
	if ( _open && _openT > 0.996f ) _openT = 1.0f;

	applyCursor( _open && _introT >= times.expandStart() );

	const anim::IntroFrame f = anim::introAt( _introT, times );

	// размеры и положение
	ImVec2 full( std::min( 780.0f * S, io.DisplaySize.x - 32.0f ), std::min( 500.0f * S, io.DisplaySize.y - 32.0f ) );
	full.x = std::max( full.x, 360.0f );
	full.y = std::max( full.y, 260.0f );
	if ( !_hasPos ) {
		_pos	= ImVec2( std::floor( ( io.DisplaySize.x - full.x ) * 0.5f ), std::floor( ( io.DisplaySize.y - full.y ) * 0.5f ) );
		_hasPos = true;
	}
	if ( _dragging ) {
		if ( io.MouseDown[0] ) {
			_pos.x += io.MouseDelta.x;
			_pos.y += io.MouseDelta.y;
		} else
			_dragging = false;
	}
	_pos.x = std::min( std::max( _pos.x, 120.0f * S - full.x ), io.DisplaySize.x - 120.0f * S );
	_pos.y = std::min( std::max( _pos.y, 0.0f ), io.DisplaySize.y - 60.0f * S );

	const float iconD	= 84.0f * S;
	const float openE	= anim::easeOutCubic( _openT );
	const ImVec2 size	= ImVec2( anim::lerp( iconD, full.x, f.expand ) * f.iconScale, anim::lerp( iconD, full.y, f.expand ) * f.iconScale );
	const ImVec2 center = ImVec2( _pos.x + full.x * 0.5f, _pos.y + full.y * 0.5f + ( _introDone ? ( 1.0f - openE ) * 14.0f * S : 0.0f ) );
	const ImVec2 mn( std::floor( center.x - size.x * 0.5f ), std::floor( center.y - size.y * 0.5f ) );
	const ImVec2 mx( mn.x + size.x, mn.y + size.y );
	const float round = anim::lerp( iconD * 0.5f, 16.0f * S, f.expand );
	const float alpha = _introDone ? openE : std::min( f.iconAlpha, 1.0f );

	ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
							 ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse |
							 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoFocusOnAppearing;
	if ( !_introDone ) flags |= ImGuiWindowFlags_NoInputs;

	// снег
	_snowT = anim::approach( _snowT, _snowEnabled ? 1.0f : 0.0f, 4.0f, dt );
	_snowCount = std::min( std::max( _snowCount, 0 ), 60 );
	_snow.setCount( _snowT > 0.01f ? size_t( _snowCount ) : 0 );
	_snow.update( dt );

	ImGui::PushStyleVar( ImGuiStyleVar_Alpha, alpha );
	ImGui::SetNextWindowPos( mn, ImGuiCond_Always );
	ImGui::SetNextWindowSize( size, ImGuiCond_Always );
	if ( ImGui::Begin( "##ui_menu", nullptr, flags ) ) {
		ImDrawList *dl = ImGui::GetWindowDrawList();

		// мягкая тень
		dl->PushClipRectFullScreen();
		for ( int i = 0; i < 4; ++i ) {
			const float g = ( 5.0f + 7.0f * float( i ) ) * S;
			dl->AddRectFilled( ImVec2( mn.x - g, mn.y - g + 8.0f * S ), ImVec2( mx.x + g, mx.y + g + 8.0f * S ),
							   u32( ImVec4( 0, 0, 0, 0.07f ) ), round + g );
		}
		dl->PopClipRect();

		dl->AddRectFilled( mn, mx, u32( col::gray( 0.040f, 0.985f ) ), round );
		dl->AddRect( mn, mx, u32( col::white( 0.10f ) ), round );

		const float sidebarW = 200.0f * S;
		if ( f.content > 0.0f ) {
			dl->AddRectFilled( mn, ImVec2( mn.x + sidebarW, mx.y ), u32( col::white( 0.022f * f.content ) ), round, ImDrawCornerFlags_Left );
			dl->AddLine( ImVec2( mn.x + sidebarW, mn.y + 14.0f * S ), ImVec2( mn.x + sidebarW, mx.y - 14.0f * S ), u32( col::white( 0.07f * f.content ) ), 1.0f );
		}

		drawSnow( dl, mn, mx, anim::smoothstep( anim::segment( f.expand, 0.55f, 1.0f ) ) );

		if ( f.content > 0.0f ) drawInterface( mn, mx, f.content, dt );

		// знак (иконка)
		const ImVec2 wCenter( center.x, center.y );
		const ImVec2 welcomeMark( wCenter.x, wCenter.y - 34.0f * S * f.expand );
		const ImVec2 headerMark( mn.x + sidebarW * 0.5f, mn.y + 46.0f * S );
		const float welcomeR = anim::lerp( iconD * 0.33f, 40.0f * S, f.expand );
		ImVec2 markC		 = lerp2( welcomeMark, headerMark, f.settle );
		float markR			 = anim::lerp( welcomeR, 17.0f * S, f.settle );
		const float rot		 = ( 1.0f - f.bloom ) * -1.2f + _introT * 0.12f;

		dl->PushClipRectFullScreen();
		if ( f.ring > 0.0f && f.ring < 1.0f && f.expand <= 0.001f ) {
			const float rr = anim::lerp( iconD * 0.5f, iconD * 0.5f + 34.0f * S, anim::easeOutCubic( f.ring ) );
			dl->AddCircle( center, rr, u32( col::white( 0.22f * ( 1.0f - f.ring ) ) ), 48, 1.5f * S );
		}
		w::DrawMark( dl, markC, markR, f.iconAlpha, f.bloom, rot );

		// приветствие
		if ( f.welcome > 0.002f ) {
			const char *msg = L( "Рады вас видеть в нашем продукте", "Welcome to our product" );
			ImFont *fnt		= fonts().large;
			float px		= fonts().largePx * S;
			ImVec2 ts		= w::TextSize( fnt, px, msg );
			if ( ts.x > size.x - 48.0f * S ) { // узкая панель
				fnt = fonts().title;
				px	= fonts().titlePx * S;
				ts	= w::TextSize( fnt, px, msg );
			}
			const float rise = ( 1.0f - f.welcome ) * 12.0f * S;
			w::Text( dl, fnt, px, ImVec2( center.x - ts.x * 0.5f, center.y + 38.0f * S + rise ), col::white( 0.95f * f.welcome ), msg );
			const char *hint = L( "Нажмите, чтобы продолжить", "Click to continue" );
			const float hpx	 = fonts().smallPx * S;
			const ImVec2 hs	 = w::TextSize( fonts().small, hpx, hint );
			w::Text( dl, fonts().small, hpx, ImVec2( center.x - hs.x * 0.5f, center.y + 38.0f * S + ts.y + 12.0f * S + rise ),
					 col::white( 0.30f * f.welcome ), hint );
		}
		dl->PopClipRect();
	}
	ImGui::End();
	ImGui::PopStyleVar();
}

void Menu::drawSnow( ImDrawList *dl, ImVec2 mn, ImVec2 mx, float alpha ) {
	if ( alpha <= 0.002f || _snow.count() == 0 ) return;
	const float S = scale(), W = mx.x - mn.x, H = mx.y - mn.y;
	dl->PushClipRect( mn, mx, true );
	for ( const Flake &fl : _snow.flakes() ) {
		const float edge = anim::smoothstep( fl.y / 0.08f ) * anim::smoothstep( ( 1.0f - fl.y ) / 0.08f );
		const float a	 = fl.alpha * edge * alpha * _snowT;
		if ( a < 0.01f ) continue;
		const ImVec2 p( mn.x + fl.x * W, mn.y + fl.y * H );
		const bool star = _snowStyle == 1 || ( _snowStyle == 2 && fl.star );
		float r			= fl.size * S;
		if ( star && r < 2.6f * S ) r = 2.6f * S;
		const ImU32 c = u32( col::white( a ) );
		if ( !star ) {
			dl->AddCircleFilled( p, r, c, 10 );
		} else {
			for ( int k = 0; k < 3; ++k ) {
				const float ang = fl.spin + float( k ) * anim::kPi / 3.0f;
				const ImVec2 d( std::cos( ang ) * r, std::sin( ang ) * r );
				dl->AddLine( ImVec2( p.x - d.x, p.y - d.y ), ImVec2( p.x + d.x, p.y + d.y ), c, std::max( 1.0f, S ) );
			}
		}
	}
	dl->PopClipRect();
}

void Menu::drawInterface( ImVec2 mn, ImVec2 mx, float ca, float dt ) {
	const float S		 = scale();
	const float sidebarW = 200.0f * S;
	ImDrawList *dl		 = ImGui::GetWindowDrawList();
	ImGuiStyle &st		 = ImGui::GetStyle();
	const float baseA	 = st.Alpha;

	// шапка — зона перетаскивания
	ImGui::SetCursorScreenPos( mn );
	ImGui::InvisibleButton( "##drag", ImVec2( mx.x - mn.x, 84.0f * S ) );
	if ( ImGui::IsItemActive() ) _dragging = true;

	// вкладки
	const int n		 = tabCount();
	const float itemH = 42.0f * S, gap = 6.0f * S, top = mn.y + 96.0f * S;
	const float selY  = top + float( _tab ) * ( itemH + gap );
	if ( _hlY < 0.0f ) _hlY = selY;
	_hlY = anim::approach( _hlY, selY, 16.0f * animSpeed(), dt );
	dl->AddRectFilled( ImVec2( mn.x + 12.0f * S, _hlY ), ImVec2( mn.x + sidebarW - 12.0f * S, _hlY + itemH ),
					   u32( col::white( 0.09f * ca ) ), 10.0f * S );

	for ( int i = 0; i < n; ++i ) {
		const ImVec2 p( mn.x + 12.0f * S, top + float( i ) * ( itemH + gap ) );
		const ImVec2 sz( sidebarW - 24.0f * S, itemH );
		ImGui::PushID( i );
		const ImGuiID id = ImGui::GetID( "tab" );
		ImGui::SetCursorScreenPos( p );
		if ( ImGui::InvisibleButton( "tab", sz ) && _tab != i ) {
			_tab	 = i;
			_tabAnim = 0.0f;
		}
		const bool hovered = ImGui::IsItemHovered();
		ImGui::PopID();

		const float sel = w::State( id, 0, i == _tab ? 1.0f : 0.0f, 14.0f );
		const float hov = w::State( id, 1, hovered ? 1.0f : 0.0f, 14.0f );
		if ( hov > 0.01f && sel < 0.99f )
			dl->AddRectFilled( p, ImVec2( p.x + sz.x, p.y + sz.y ), u32( col::white( 0.04f * hov * ( 1.0f - sel ) * ca ) ), 10.0f * S );
		const float bodyPx = fonts().bodyPx * S;
		const ImVec4 tc	   = mix( mix( col::textDim(), col::white( 0.80f ), hov ), col::white( 0.98f ), sel );
		dl->AddCircleFilled( ImVec2( p.x + 18.0f * S, p.y + itemH * 0.5f ), ( 2.2f + 1.2f * sel ) * S,
							 u32( ImVec4( 1, 1, 1, ( 0.25f + 0.75f * sel ) * ca ) ), 12 );
		w::Text( dl, fonts().body, bodyPx, ImVec2( p.x + 36.0f * S + 2.0f * S * hov, p.y + ( itemH - bodyPx ) * 0.5f ),
				 ImVec4( tc.x, tc.y, tc.z, tc.w * ca ), tabName( i ) );
	}

	const char *hint = L( "INSERT — скрыть", "INSERT - hide" );
	const float hpx	 = fonts().smallPx * S;
	const ImVec2 hs	 = w::TextSize( fonts().small, hpx, hint );
	w::Text( dl, fonts().small, hpx, ImVec2( mn.x + ( sidebarW - hs.x ) * 0.5f, mx.y - 30.0f * S ), col::white( 0.28f * ca ), hint );

	// заголовок вкладки
	_tabAnim = anim::approach( _tabAnim, 1.0f, 11.0f * animSpeed(), dt );
	if ( _tabAnim > 0.995f ) _tabAnim = 1.0f;
	const float te = anim::easeOutCubic( _tabAnim );
	const float cx = mn.x + sidebarW;
	w::Text( dl, fonts().title, fonts().titlePx * S, ImVec2( cx + 28.0f * S + ( 1.0f - te ) * 10.0f * S, mn.y + 28.0f * S ),
			 col::white( 0.96f * te * ca ), tabName( _tab ) );
	dl->AddLine( ImVec2( cx + 28.0f * S, mn.y + 84.0f * S ), ImVec2( mx.x - 28.0f * S, mn.y + 84.0f * S ), u32( col::white( 0.07f * ca ) ), 1.0f );

	// содержимое вкладки
	const ImVec2 cp( cx + 20.0f * S, mn.y + 92.0f * S );
	const ImVec2 cs( mx.x - 20.0f * S - cp.x, mx.y - 16.0f * S - cp.y );
	if ( cs.x < 40.0f || cs.y < 40.0f ) return;

	ImGui::SetCursorScreenPos( cp );
	ImGui::PushID( _tab );
	ImGui::PushStyleColor( ImGuiCol_ChildBg, ImVec4( 0, 0, 0, 0 ) );
	ImGui::PushStyleVar( ImGuiStyleVar_Alpha, baseA * te * ca );
	ImGui::BeginChild( "##content", cs, false, ImGuiWindowFlags_NoBackground );
	const float off = ( 1.0f - te ) * 16.0f * S;
	if ( off > 0.5f ) ImGui::Dummy( ImVec2( 1.0f, off ) );
	drawTabContent( _tab );
	ImGui::EndChild();
	ImGui::PopStyleVar();
	ImGui::PopStyleColor();
	ImGui::PopID();
}

void Menu::drawTabContent( int index ) {
	if ( index <= 0 ) {
		drawFeaturesTab();
	} else if ( index - 1 < int( _customTabs.size() ) ) {
		if ( _customTabs[index - 1].draw ) _customTabs[index - 1].draw();
	} else {
		drawSettingsTab();
	}
}

void Menu::drawFeaturesTab() {
	const float S = scale();
	if ( _features.empty() ) {
		ImGuiWindow *win = ImGui::GetCurrentWindow();
		const float W	 = ImGui::GetContentRegionAvailWidth();
		const float H	 = 132.0f * S;
		const ImVec2 p	 = win->DC.CursorPos;
		ImGui::ItemSize( ImVec2( W, H ) );
		ImDrawList *dl = win->DrawList;
		dl->AddRectFilled( p, ImVec2( p.x + W, p.y + H ), u32( col::white( 0.025f ) ), 12.0f * S );
		dl->AddRect( p, ImVec2( p.x + W, p.y + H ), u32( col::white( 0.07f ) ), 12.0f * S );
		const char *t1 = L( "Функции пока не добавлены", "No features registered yet" );
		const char *t2 = L( "Модули регистрируют их через Menu::addFeature()", "Modules register them via Menu::addFeature()" );
		const float p1 = fonts().bodyPx * S, p2 = fonts().smallPx * S;
		const ImVec2 s1 = w::TextSize( fonts().body, p1, t1 ), s2 = w::TextSize( fonts().small, p2, t2 );
		w::Text( dl, fonts().body, p1, ImVec2( p.x + ( W - s1.x ) * 0.5f, p.y + H * 0.5f - s1.y - 2.0f * S ), col::textDim(), t1 );
		w::Text( dl, fonts().small, p2, ImVec2( p.x + ( W - s2.x ) * 0.5f, p.y + H * 0.5f + 6.0f * S ), col::textFaint(), t2 );
		return;
	}

	const float baseA = ImGui::GetStyle().Alpha;
	for ( Feature &fe : _features ) {
		ImGui::PushID( &fe );
		w::Toggle( fe.name.c_str(), fe.description.empty() ? nullptr : fe.description.c_str(), &fe.enabled );
		if ( fe.drawOptions ) {
			const ImGuiID id = ImGui::GetID( "opts" );
			const float open = w::State( id, 3, fe.enabled ? 1.0f : 0.0f, 12.0f );
			if ( open > 0.004f ) {
				const float h = std::max( 1.0f, fe.measuredH * anim::easeInOutCubic( open ) ); // 0 в BeginChild = «всё доступное место»
				// NoScrollbar в этой версии ImGui отключает пересылку колеса родителю, поэтому полосу прячем размером 0
				ImGui::PushStyleVar( ImGuiStyleVar_Alpha, baseA * open );
				ImGui::PushStyleVar( ImGuiStyleVar_ScrollbarSize, 0.0f );
				ImGui::BeginChild( "opts", ImVec2( 0, h ), false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse );
				fe.drawOptions();
				fe.measuredH = ImGui::GetCursorPosY();
				ImGui::EndChild();
				ImGui::PopStyleVar( 2 );
			}
		}
		ImGui::PopID();
	}
}

void Menu::drawSettingsTab() {
	w::Section( L( "ИНТЕРФЕЙС", "INTERFACE" ) );
	w::Toggle( L( "Снегопад", "Snowfall" ), L( "Медленно падающие снежинки на фоне меню", "Slowly falling snow in the menu background" ), &_snowEnabled );

	const float on = w::State( ImGui::GetID( "snowopt" ), 0, _snowEnabled ? 1.0f : 0.0f, 10.0f );
	ImGui::PushStyleVar( ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * ( 0.40f + 0.60f * on ) );
	w::SliderInt( L( "Количество снежинок", "Snowflake count" ), &_snowCount, 0, 60 );
	const char *styles[3] = { L( "Точки", "Dots" ), L( "Звёзды", "Stars" ), L( "Вперемешку", "Mixed" ) };
	w::Segmented( "##snowstyle", styles, 3, &_snowStyle );
	ImGui::PopStyleVar();

	w::Section( L( "АНИМАЦИИ И МАСШТАБ", "ANIMATION AND SCALE" ) );
	w::SliderFloat( L( "Скорость анимаций", "Animation speed" ), &_animWanted, 0.5f, 2.0f, "%.2fx" );
	w::SliderFloat( L( "Масштаб интерфейса", "Interface scale" ), &_scaleWanted, 0.8f, 1.5f, "%.2fx" );

	w::Section( L( "ИНФОРМАЦИЯ", "INFO" ) );
	char buf[32];
	std::snprintf( buf, sizeof( buf ), "%.0f", ImGui::GetIO().Framerate );
	w::Info( "FPS", buf );
	w::Info( L( "Клавиша меню", "Menu key" ), "Insert" );
	ImGui::Dummy( ImVec2( 1, 8.0f * scale() ) );
}

} // namespace ui
