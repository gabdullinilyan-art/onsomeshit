#include "SREvents.h"
#include <imgui.h>

#include "../base.h"
#include "../d3d9/imgui/examples/imgui_impl_win32.h"

static WNDPROC hOrigProc = nullptr;
static WNDPROC hOrigProcImGui = nullptr;
SREvents *SREvents::self = nullptr;

extern LRESULT ImGui_ImplWin32_WndProcHandler( HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam );
LRESULT WINAPI WndProcImGui( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) {
	if ( g_vars.gameSatate == 9 ) {
		if ( !g_vars.isMenuOpened ) {
			if ( uMsg == WM_CHAR ) {
				wchar_t wch;
				MultiByteToWideChar( CP_ACP, MB_PRECOMPOSED, (char *)&wParam, 1, &wch, 1 );
				ImGui::GetIO().AddInputCharacter( wch );
			} else if ( ImGui_ImplWin32_WndProcHandler( hwnd, uMsg, wParam, lParam ) )
				return CallWindowProc( hOrigProcImGui, hwnd, 0, 0, 0 );
		}
	}
	return CallWindowProc( hOrigProcImGui, hwnd, uMsg, wParam, lParam );
}

void init_ImGui_events() {
	hOrigProcImGui = reinterpret_cast<WNDPROC>(
		SetWindowLongA( g_vars.hwnd, GWL_WNDPROC, reinterpret_cast<LONG>( WndProcImGui ) ) );
}

void deinit_ImGui_events() {
	SetWindowLongA( g_vars.hwnd, GWL_WNDPROC, reinterpret_cast<LONG>( hOrigProcImGui ) );
}

LRESULT WINAPI WndProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) {
	if ( g_class.events ) {
		if ( hwnd == g_vars.hwnd )
			if ( !g_class.events->Event( uMsg, wParam, lParam ) )
				return CallWindowProc( hOrigProc, hwnd, 0, 0, 0 );
	}
	if ( uMsg != 0x112 || ( wParam & 0xFFF0 ) != 0xF100 )
		return CallWindowProc( hOrigProc, hwnd, uMsg, wParam, lParam );
	return 0;
}

SREvents::SREvents() {
	eventHook = false;
	hOrigProc = reinterpret_cast<WNDPROC>(
		SetWindowLongA( g_vars.hwnd, GWL_WNDPROC, reinterpret_cast<LONG>( WndProc ) ) );

	//	script = new CCallHook( reinterpret_cast<void *>( 0x0046A1E7 ), 5, 0, cp_after, sc_all, e_jmp );
	main = new CCallHook( reinterpret_cast<void *>( 0x00748DA3 ), 6, 0, cp_after, sc_all, e_jmp );
	cpad = new CCallHook( (void *)0x0000541E1C );
	cpad->enable( this, &SREvents::CPad__UpdateHook );

	//	script->enable( this, &SREvents::Script );
	main->enable( this, &SREvents::Main );

	//	moduleList = getModuleList();
	//	needUpdateModuleList = false;
}

SREvents::~SREvents() {
	SetWindowLongA( g_vars.hwnd, GWL_WNDPROC, reinterpret_cast<LONG>( hOrigProc ) );

	delete cpad;
	delete script;
	delete main;
}

SREvents *SREvents::Instance() {
	if ( !self ) self = new SREvents();
	return self;
}

void SREvents::DeleteInstance() {
	if ( !self ) return;
	delete self;
	self = nullptr;
}

bool SREvents::isKeyDown( int key ) {
	return keyDown[key];
}

bool SREvents::isCode( std::string code ) {
	std::transform( code.begin(), code.end(), code.begin(), ::toupper );
	if ( codeLen < code.length() ) return false;

	for ( int i = codeLen - code.length(); i < codeLen; ++i )
		if ( this->code[i] != ( uint32_t )( code[i - ( codeLen - code.length() )] ) ) return false;

	memset( this->code, 0, sizeof( this->code ) );
	codeLen = 0;
	return true;
}

bool SREvents::isKeyComboDown( KeyCombo combo ) {
	if ( combo.size() == 0 ) return false;
	for ( int key : combo ) {
		if ( !keyDown[key] ) return false;
	}
	return true;
}

void SREvents::pressKey( int key, uint32_t time_ms ) {
	emuls[key] = { time_ms, false };
}

void SREvents::addCode( std::string code ) {
	std::transform( code.begin(), code.end(), code.begin(), ::toupper );
	if ( std::find( codes.begin(), codes.end(), code ) == codes.end() ) codes.push_back( code );
}

void SREvents::addCombo( KeyCombo combo, std::string name ) {
	combos[name] = combo;
}

KeyCombo SREvents::getCombo( std::string name ) {
	return combos[name];
}

void SREvents::deleteCode( std::string code ) {
	int i = 0;
	for ( auto &buf : codes ) {
		if ( buf == code ) codes.erase( codes.begin() + i );
		++i;
	}
}

void SREvents::deleteCombo( std::string comboName ) {
	combos.erase( comboName );
}

void SREvents::hookEvent() {
	eventHook = true;
}

uint16_t SREvents::gameKeyState( SRKeys::GameKeys id ) {
	return keyState[id.number];
}

void SREvents::setGameKeyState( SRKeys::GameKeys id, uint16_t state ) {
	newKeyState[id.number] = state;
}

std::deque<MODULEENTRY32> SREvents::modules() {
	return moduleList;
}

bool SREvents::Event( UINT uMsg, WPARAM wParam, LPARAM lParam ) {
	onEventProc( uMsg, wParam, lParam );

	if ( uMsg == WM_XBUTTONDOWN && ( wParam == 0x10020 || wParam == 0x20040 ) ) {
		if ( wParam == 0x10020 )
			wParam = VK_XBUTTON1;
		else if ( wParam == 0x20040 )
			wParam = VK_XBUTTON2;
		processKeyDown( wParam );
	} else if ( uMsg == WM_XBUTTONUP && ( wParam == 0x10000 || wParam == 0x20000 ) ) {
		if ( wParam == 0x10000 )
			wParam = VK_XBUTTON1;
		else if ( wParam == 0x20000 )
			wParam = VK_XBUTTON2;
		processKeyUp( wParam );
	} else if ( uMsg == WM_LBUTTONDOWN )
		processKeyDown( VK_LBUTTON );
	else if ( uMsg == WM_LBUTTONUP )
		processKeyUp( VK_LBUTTON );
	else if ( uMsg == WM_RBUTTONDOWN )
		processKeyDown( VK_RBUTTON );
	else if ( uMsg == WM_RBUTTONUP )
		processKeyUp( VK_RBUTTON );
	else if ( uMsg == WM_MBUTTONDOWN )
		processKeyDown( VK_MBUTTON );
	else if ( uMsg == WM_MBUTTONUP )
		processKeyUp( VK_MBUTTON );
	else if ( uMsg == WM_LBUTTONDBLCLK ) {
		processKeyDown( VK_LBUTTON );
		processKeyUp( VK_LBUTTON );
	} else if ( uMsg == WM_RBUTTONDBLCLK ) {
		processKeyDown( VK_RBUTTON );
		processKeyUp( VK_RBUTTON );
	} else if ( uMsg == WM_MBUTTONDBLCLK ) {
		processKeyDown( VK_MBUTTON );
		processKeyUp( VK_MBUTTON );
	} else if ( uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN || uMsg == WM_KEYUP || uMsg == WM_SYSKEYUP ) {

		if ( wParam == VK_SHIFT || wParam == VK_CONTROL || wParam == VK_MENU ) {
			int scancode = ( lParam >> 16 ) & 0x00FF;
			if ( scancode == MapVirtualKey( VK_LSHIFT, 0 ) )
				wParam = VK_LSHIFT;
			else if ( scancode == MapVirtualKey( VK_RSHIFT, 0 ) )
				wParam = VK_RSHIFT;
			else if ( scancode == MapVirtualKey( VK_LCONTROL, 0 ) )
				wParam = VK_LCONTROL;
			else if ( scancode == MapVirtualKey( VK_RCONTROL, 0 ) )
				wParam = VK_RCONTROL;
			else if ( scancode == MapVirtualKey( VK_LMENU, 0 ) )
				wParam = VK_LMENU;
			else if ( scancode == MapVirtualKey( VK_RMENU, 0 ) )
				wParam = VK_RMENU;
			if ( uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN )
				processKeyDown( wParam );
			else if ( uMsg == WM_KEYUP || uMsg == WM_SYSKEYUP )
				processKeyUp( wParam );
		} else {
			if ( uMsg == WM_KEYDOWN || uMsg == WM_SYSKEYDOWN ) {
				processKeyDown( wParam );
				if ( codeLen == 120 ) {
					memcpy( code, (void *)( (size_t)code + sizeof( uint8_t ) ), 127 * sizeof( uint8_t ) );
					code[119] = wParam;
					code[120] = 0;
				} else {
					code[codeLen++] = wParam;
				}
				processCodes();
			} else if ( uMsg == WM_KEYUP || uMsg == WM_SYSKEYUP )
				processKeyUp( wParam );
		}
	} else if ( uMsg == WM_MOUSEWHEEL ) {
		if ( GET_WHEEL_DELTA_WPARAM( wParam ) < 0 )
			onScrollDown();
		else
			onScrollUp();
	}

	if ( eventHook ) {
		eventHook = false;
		return false;
	}
	return true;
}

void SREvents::Script() {
	onScriptLoop();

	for ( auto it = emuls.begin(); it != emuls.end(); it++ ) {
		if ( !it->second.second ) {
			keybd_event( it->first, 0, 0, 0 );
			it->second.first += GetTickCount();
			it->second.second = true;
		} else if ( it->second.second && it->second.first < GetTickCount() ) {
			keybd_event( it->first, 0, 2, 0 );
			emuls.erase( it );
			it = emuls.begin();
			if ( !emuls.size() ) break;
		}
	}
}

void SREvents::Main() {
	onMainLoop();

	//	if ( !needUpdateModuleList ) return;

	//	auto modules = getModuleList();
	//	if ( modules.empty() ) return;

	//	if ( modules.size() != moduleList.size() ) {
	//		auto hasModuleOld = []( std::deque<MODULEENTRY32> oldModules, MODULEENTRY32 &module ) {
	//			for ( auto &mod : oldModules )
	//				if ( !strcmp( mod.szModule, module.szModule ) )
	//					if ( !strcmp( mod.szExePath, module.szExePath ) )
	//						if ( mod.hModule == module.hModule ) return true;
	//			return false;
	//		};

	//		if ( modules.size() > moduleList.size() ) {
	//			for ( auto &mod : modules )
	//				if ( !hasModuleOld( moduleList, mod ) ) {
	//					onInject( mod );
	//				}
	//		} else {
	//			for ( auto &mod : moduleList )
	//				if ( !hasModuleOld( modules, mod ) ) {
	//					onDeinject( mod );
	//				}
	//		}
	//		moduleList = modules;
	//	}

	//	needUpdateModuleList = false;
}

void SREvents::Inject() {
	needUpdateModuleList = true;
}

void SREvents::Deinject() {
	needUpdateModuleList = true;
}

void SREvents::processKeyDown( int key ) {
	if ( !keyDown[key] ) {
		keys++;
		keyDown[key] = true;
		onKeyPressed( key );
		for ( auto combo : combos ) processCombo( combo.first );
	}
	onKeyDown( key );
}

void SREvents::processKeyUp( int key ) {
	keyDown[key] = false;
	onKeyUp( key );
	keys--;
}

void SREvents::processCodes() {
	for ( std::string buf : codes ) {

		if ( codeLen < buf.length() ) continue;

		auto str = (char *)( (size_t)code + ( codeLen - buf.length() ) );
		if ( buf == str ) onCode( buf );
		onDebugCode( buf, str, (char *)code );
	}
}

void SREvents::processCombo( std::string comboName ) {
	KeyCombo combo = combos[comboName];
	for ( int comboKey : combo )
		if ( !keyDown[comboKey] ) return;
	onCombo( comboName );
}

void SREvents::CPad__UpdateHook() {
	uint16_t *gameKeys = (uint16_t *)0xB73458;
	for ( size_t i = 0; i < 24; ++i ) {
		onGameKeyState( i, gameKeys[i] );
		if ( keyState[i] != gameKeys[i] ) onGameKeyStateChanged( i, gameKeys[i] );
		keyState[i] = gameKeys[i];
		if ( newKeyState[i] ) {
			gameKeys[i] = newKeyState[i];
			newKeyState[i] = 0;
		}
	}
}
