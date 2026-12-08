#include "SRKeys.h"
#include <regex>

struct key_alias {
	int	  key;
	char *name;
};
static struct key_alias key_alias[] = {
	{ VK_LBUTTON, "VK_LBUTTON" },
	{ VK_RBUTTON, "VK_RBUTTON" },
	{ VK_MBUTTON, "VK_MBUTTON" },
	{ VK_XBUTTON1, "VK_XBUTTON1" },
	{ VK_XBUTTON2, "VK_XBUTTON2" },
	{ VK_BACK, "VK_BACK" },
	{ VK_TAB, "VK_TAB" },
	{ VK_CAPITAL, "VK_CAPITAL" },
	{ VK_RETURN, "VK_RETURN" },
	{ VK_SHIFT, "VK_SHIFT" },
	{ VK_LSHIFT, "VK_LSHIFT" },
	{ VK_RSHIFT, "VK_RSHIFT" },
	{ VK_CONTROL, "VK_CONTROL" },
	{ VK_LCONTROL, "VK_LCONTROL" },
	{ VK_RCONTROL, "VK_RCONTROL" },
	{ VK_MENU, "VK_MENU" },
	{ VK_LMENU, "VK_LMENU" },
	{ VK_RMENU, "VK_RMENU" },
	{ VK_SPACE, "VK_SPACE" },
	{ VK_PRIOR, "VK_PRIOR" },
	{ VK_NEXT, "VK_NEXT" },
	{ VK_END, "VK_END" },
	{ VK_HOME, "VK_HOME" },
	{ VK_LEFT, "VK_LEFT" },
	{ VK_UP, "VK_UP" },
	{ VK_RIGHT, "VK_RIGHT" },
	{ VK_DOWN, "VK_DOWN" },
	{ VK_INSERT, "VK_INSERT" },
	{ VK_DELETE, "VK_DELETE" },
	{ VK_PAUSE, "VK_PAUSE" },
	{ VK_NUMPAD0, "VK_NUMPAD0" },
	{ VK_NUMPAD1, "VK_NUMPAD1" },
	{ VK_NUMPAD2, "VK_NUMPAD2" },
	{ VK_NUMPAD3, "VK_NUMPAD3" },
	{ VK_NUMPAD4, "VK_NUMPAD4" },
	{ VK_NUMPAD5, "VK_NUMPAD5" },
	{ VK_NUMPAD6, "VK_NUMPAD6" },
	{ VK_NUMPAD7, "VK_NUMPAD7" },
	{ VK_NUMPAD8, "VK_NUMPAD8" },
	{ VK_NUMPAD9, "VK_NUMPAD9" },
	{ VK_MULTIPLY, "VK_MULTIPLY" },
	{ VK_ADD, "VK_ADD" },
	{ VK_SEPARATOR, "VK_SEPARATOR" },
	{ VK_SUBTRACT, "VK_SUBTRACT" },
	{ VK_DECIMAL, "VK_DECIMAL" },
	{ VK_DIVIDE, "VK_DIVIDE" },
	{ VK_F1, "VK_F1" },
	{ VK_F2, "VK_F2" },
	{ VK_F3, "VK_F3" },
	{ VK_F4, "VK_F4" },
	{ VK_F5, "VK_F5" },
	{ VK_F6, "VK_F6" },
	{ VK_F7, "VK_F7" },
	{ VK_F8, "VK_F8" },
	{ VK_F9, "VK_F9" },
	{ VK_F10, "VK_F10" },
	{ VK_F11, "VK_F11" },
	{ VK_F12, "VK_F12" },
	{ VK_F13, "VK_F13" },
	{ VK_F14, "VK_F14" },
	{ VK_F15, "VK_F15" },
	{ VK_F16, "VK_F16" },
	{ VK_F17, "VK_F17" },
	{ VK_F18, "VK_F18" },
	{ VK_F19, "VK_F19" },
	{ VK_F20, "VK_F19" },
	{ VK_F21, "VK_F21" },
	{ VK_F22, "VK_F22" },
	{ VK_F23, "VK_F23" },
	{ VK_F24, "VK_F24" },
	{ VK_OEM_PLUS, "VK_OEM_PLUS" },
	{ VK_OEM_COMMA, "VK_OEM_COMMA" },
	{ VK_OEM_MINUS, "VK_OEM_MINUS" },
	{ VK_OEM_PERIOD, "VK_OEM_PERIOD" },
	{ VK_OEM_1, "VK_OEM_1" },
	{ VK_OEM_2, "VK_OEM_2" },
	{ VK_OEM_3, "VK_OEM_3" },
	{ VK_OEM_4, "VK_OEM_4" },
	{ VK_OEM_5, "VK_OEM_5" },
	{ VK_OEM_6, "VK_OEM_6" },
	{ VK_OEM_7, "VK_OEM_7" },
	{ VK_OEM_8, "VK_OEM_8" },
	{ VK_BROWSER_BACK, "VK_BROWSER_BACK" },
	{ VK_BROWSER_FORWARD, "VK_BROWSER_FORWARD" },
	{ VK_BROWSER_REFRESH, "VK_BROWSER_REFRESH" },
	{ VK_BROWSER_STOP, "VK_BROWSER_STOP" },
	{ VK_BROWSER_SEARCH, "VK_BROWSER_SEARCH" },
	{ VK_BROWSER_FAVORITES, "VK_BROWSER_FAVORITES" },
	{ VK_BROWSER_HOME, "VK_BROWSER_HOME" },
	{ VK_VOLUME_MUTE, "VK_VOLUME_MUTE" },
	{ VK_VOLUME_UP, "VK_VOLUME_UP" },
	{ VK_VOLUME_DOWN, "VK_VOLUME_DOWN" },
	{ VK_MEDIA_NEXT_TRACK, "VK_MEDIA_NEXT_TRACK" },
	{ VK_MEDIA_PREV_TRACK, "VK_MEDIA_PREV_TRACK" },
	{ VK_MEDIA_STOP, "VK_MEDIA_STOP" },
	{ VK_MEDIA_PLAY_PAUSE, "VK_MEDIA_PLAY_PAUSE" },
	{ VK_LAUNCH_MAIL, "VK_LAUNCH_MAIL" },
	{ VK_LAUNCH_MEDIA_SELECT, "VK_MEDIA_PREV_TRACK" },
	{ VK_LAUNCH_APP1, "VK_LAUNCH_APP1" },
	{ VK_LAUNCH_APP2, "VK_LAUNCH_APP2" },
	{ 0, "&0" },
};

std::string SRKeys::getKey( int key ) {
	if ( ( key >= 'A' && key <= 'Z' ) || ( key >= '0' && key <= '9' ) ) {
		std::string str;
		str.push_back( (char)key );
		return str;
	}

	for ( int i = 0; key_alias[i].key != 0; ++i )
		if ( key == key_alias[i].key ) return key_alias[i].name;
	return "&0";
}

int SRKeys::getKey( std::string key ) {
	const std::regex keyId( R"(<d+>)" );
	std::smatch		 smatch;
	SRString::toUpper( key );
	if ( key.length() == 1 ) {
		char ch = key[0];
		if ( ch >= 'A' && ch <= 'Z' ) return (int)ch;
		if ( ch >= '0' && ch <= '9' ) return (int)ch;
	}
	for ( int i = 0; key_alias[i].key != 0; ++i )
		if ( key == key_alias[i].name ) return key_alias[i].key;
	if ( std::regex_match( key, smatch, keyId ) ) return std::stoi( key );
	return 0;
}

std::deque<int> SRKeys::createCombo( std::string keys, char sep ) {
	std::deque<int> combo;
	auto keyList = SRString::split( keys, sep );

	for ( std::string key : keyList ) combo.push_back( getKey( key ) );

	return combo;
}

std::string SRKeys::combo2string( std::deque<int> combo, char sep ) {
	std::string str;

	for ( auto &key : combo ) {
		if ( !str.empty() ) str.push_back( sep );
		str += getKey( key );
	}

	return str;
}

bool SRKeys::isComboValid( std::deque< int > combo ) {
	if ( combo.empty() ) return false;
	if ( combo.size() < 2 ) return false;
	for ( auto &key : combo )
		if ( key == 0 ) return false;
	return true;
}

SRKeys::GameKeys::GameKeys( int keyId ) {
	number = keyId;
}

SRKeys::GameKeys::GameKeys( SRKeys::GameKeysOnFoot foot ) {
	onFoot = foot;
}

SRKeys::GameKeys::GameKeys( SRKeys::GameKeysVehicle veh ) {
	vehicle = veh;
}
