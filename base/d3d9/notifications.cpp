#include "notifications.h"
#include "d3drender.h"
#include "../base.h"

SRNotifications::SRNotifications( CD3DFont *font ) {
	_readTime = 100;
	_reactionTime = 1500;
	_pos = {0, 0};
	_limit = 1;
	_color = eCdWhite;
	_font = font;

	if ( _font == nullptr ) {
		_font = g_class.DirectX->d3d9_CreateFont( "Tahoma", 9 );
		_fontIsCreated = true;
	} else
		_fontIsCreated = false;

	_present = g_class.DirectX->onDraw.connect( this, &SRNotifications::Present );
}

SRNotifications::~SRNotifications() {
	if ( !g_class.DirectX ) return;
	g_class.DirectX->onDraw.disconnect( _present );
	if ( _fontIsCreated ) g_class.DirectX->d3d9_ReleaseFont( _font );
}

void SRNotifications::addText( std::string_view text, int additionalTime ) {
	if ( _queue.size() == _limit ) _queue.pop_front();

	_queue.push_back(
		{std::string( text ), GetTickCount() + additionalTime + _reactionTime + _readTime * text.length()} );
}

void SRNotifications::setPosition( POINT pos ) { _pos = pos; }

POINT SRNotifications::position() { return _pos; }

void SRNotifications::setLimit( int limit ) { _limit = limit; }

int SRNotifications::limit() { return _limit; }

void SRNotifications::setColor( SRColor color ) { _color = color; }

SRColor SRNotifications::color() { return _color; }

void SRNotifications::setReadTime( int time ) { _readTime = time; }

int SRNotifications::readTime() { return _readTime; }

void SRNotifications::setReactionTime( int time ) { _reactionTime = time; }

int SRNotifications::reactionTime() { return _reactionTime; }

void SRNotifications::Present() {
	if ( g_vars.isMenuOpened ) return;

	while ( _queue.size() > _limit ) _queue.pop_front();

	for ( int i = 0; i < _queue.size(); ++i ) {
		if ( _queue[i].second < GetTickCount() ) {
			_queue.erase( _queue.begin() + i );
			--i;
			continue;
		}
		_font->PrintShadow( _pos.x, _pos.y + _font->DrawHeight() * i, _color, _queue[i].first );
	}
}
