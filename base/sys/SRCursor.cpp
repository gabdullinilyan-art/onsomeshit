#include "SRCursor.h"
#include <imgui.h>

SRCursor *SRCursor::self = nullptr;

SRCursor::SRCursor() {
	_cursor = IDC_ARROW;
	_localState = false;
}

SRCursor::~SRCursor() { hideCursor(); }

SRCursor *SRCursor::Instance() {
	if ( !self ) self = new SRCursor();
	return self;
}

void SRCursor::DeleteInstance() {
	if ( !self ) return;

	delete self;
	self = nullptr;
}

void SRCursor::showCursor() {
	// disable keyboard process
	memsafe::set( (void *)0x541DF5, 0x90, 5 );
	// disable mouse process
	memsafe::set( (void *)0x53F417, 0x90, 5 );
	// disable camera process
	memsafe::copy( (void *)0x53F41F, {0x33, 0xC0, 0x0F, 0x84} );
	memsafe::write<byte>( (void *)0x6194A0, 0xC3 );
	// show cursor
	_localState = true;
    ImGui::GetIO().MouseDrawCursor = true;
	onShow();
}

void SRCursor::showCursor( LPCTSTR cursor ) {
	setCursor( cursor );
	showCursor();
}

void SRCursor::hideCursor() {
	memsafe::copy( (void *)0x541DF5, {0xE8, 0x46, 0xF3, 0xFE, 0xFF} );
	memsafe::copy( (void *)0x53F417, {0xE8, 0xB4, 0x7A, 0x20, 0x00} );
	memsafe::copy( (void *)0x53F41F, {0x85, 0xC0, 0x0F, 0x8C} );
	memsafe::write<byte>( (void *)0x6194A0, 0xE9 );
	_localState = false;
	SetCursor( LoadCursor( nullptr, nullptr ) );
	ImGui::GetIO().MouseDrawCursor = false;
	onHide();
}

void SRCursor::toggleCursor( bool state ) {
	if ( state )
		showCursor();
	else
		hideCursor();
	onToggle( state );
}

void SRCursor::toggleCursor( bool state, LPCTSTR cursor ) {
	setCursor( cursor );
	toggleCursor( state );
}

bool SRCursor::isCursorShowed() { return isCursorHiden() ^ true; }

bool SRCursor::isCursorHiden() {
	if ( memsafe::compare( (void *)0x541DF5, {0xE8, 0x46, 0xF3, 0xFE, 0xFF} ) &&
		 memsafe::compare( (void *)0x53F417, {0xE8, 0xB4, 0x7A, 0x20, 0x00} ) &&
		 memsafe::compare( (void *)0x53F41F, {0x85, 0xC0, 0x0F, 0x8C} ) &&
		 memsafe::read<byte>( (void *)0x6194A0 ) == 0xE9 )
		return true;
	return false;
}

bool SRCursor::isLocalCursorShowed() { return _localState; }

bool SRCursor::isLocalCursorHiden() { return _localState ^ true; }

bool SRCursor::isShowed() { return _localState && isCursorShowed(); }

bool SRCursor::isHiden() { return isShowed() ^ true; }

void SRCursor::setCursor( LPCTSTR cursor ) {
	_cursor = cursor;
	onChange( cursor );
}

LPCTSTR SRCursor::cursor() { return _cursor; }
