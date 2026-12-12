#include <string>
#include <string_view>
#include "loader.h"
#include "../SilentAim.h"
#include <d3d9/proxydirectx.h>
#include <regex>


std::string_view PROJECT_NAME = "SilentAim";
stGlobalHandles g_handle;
stGlobalClasses g_class;
stGlobalPVars g_vars;

static SilentAim *pSilentAim = static_cast< SilentAim * >( nullptr );
static std::string PLUGIN_NAME;
static std::string PLUGIN_PATH;
static HMODULE PLUGIN_MODULE;

bool InstallD3DHook() {
	static bool isDxHooked = false;
	auto device			   = *reinterpret_cast< IDirect3DDevice9 ** >( 0xC97C28 );
	if ( !device ) return false;
	if ( isDxHooked ) return true;
	isDxHooked		= true;
	g_class.DirectX = new hookIDirect3DDevice9( device );
	*reinterpret_cast< IDirect3DDevice9 ** >( 0xC97C28 ) =
		dynamic_cast< IDirect3DDevice9 * >( g_class.DirectX );
	return true;
}

CALLHOOK GameLoop() {
	g_class.cursor = SRCursor::Instance();
	g_handle.d3d9  = GetModuleHandleA( "d3d9.dll" );
	if ( g_handle.d3d9 == nullptr || g_handle.d3d9 == reinterpret_cast< HANDLE >( -1 ) ) return;
	if ( !InstallD3DHook() ) return;

	g_vars.pluginName = PLUGIN_NAME;
	g_vars.pluginPath = PLUGIN_PATH;
	g_handle.plugin	  = PLUGIN_MODULE;

	if ( g_vars.gameSatate < 9 ) return;

	static bool hooked = false;
	if ( hooked ) return;
	hooked = true;

	init_ImGui_events();
	g_class.events = SREvents::Instance();

	// Initialize the custom menu only after the DirectX/ImGui context exists.
	ui::Menu *menuUi = ui::Menu::Instance();
	if ( menuUi ) {
		menuUi->setup();
		g_class.DirectX->onImGuiDraw += [menuUi]() {
			menuUi->render();
		};
	}

	pSilentAim = new SilentAim();
}

BOOL APIENTRY DllMain( HMODULE hModule, DWORD dwReasonForCall, LPVOID ) {
	static CCallHook *gameloopHook;

	if ( dwReasonForCall == DLL_PROCESS_ATTACH ) {

		char name[256];
		GetModuleFileNameA( hModule, name, 256 );
		std::cmatch m;
		std::regex re( R"((.*\\)((.*).*))", std::regex::icase );
		std::string fullPluginName;
		if ( std::regex_match( name, m, re ) ) {
			PLUGIN_PATH	   = m[1].str();
			fullPluginName = m[2].str();
			PLUGIN_NAME	   = m[3].str();
		}

		gameloopHook = new CCallHook( reinterpret_cast< void * >( 0x00748DA3 ), 6 );
		gameloopHook->enable( GameLoop );
	} else if ( dwReasonForCall == DLL_THREAD_ATTACH ) {
		if ( g_class.events ) g_class.events->Inject();
	} else if ( dwReasonForCall == DLL_THREAD_DETACH ) {
		if ( g_class.events ) g_class.events->Deinject();
	} else if ( dwReasonForCall == DLL_PROCESS_DETACH ) {
		delete gameloopHook;
		gameloopHook = nullptr;
		deinit_ImGui_events();
		if ( g_class.events ) { g_class.events->DeleteInstance(); g_class.events = nullptr; }
		if ( g_class.cursor ) { g_class.cursor->DeleteInstance(); g_class.cursor = nullptr; }
		if ( g_class.DirectX ) {
			if ( g_class.DirectX->d3d9_destroy() ) delete g_class.DirectX;
			g_class.DirectX = nullptr;
		}
		delete pSilentAim;
		pSilentAim = nullptr;
	}

	return TRUE;
}

int MessageBox( std::string_view text, std::string_view title, UINT type ) {
	return MessageBoxA( g_vars.hwnd, text.data(), title.data(), type );
}
