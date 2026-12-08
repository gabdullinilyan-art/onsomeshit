#include "ImTextColored.h"
#include "ImDummy.h"
#include "ImSameLine.h"
#include "../../../sys/SRString.hpp"

ImTextColored::ImTextColored( std::string_view str, const SRColor &clr ) : ImText( str ), color( clr ) {}

std::deque<ImBase *> ImTextColored::fromFormatedString( const std::string &str, SRColor clr ) {
	std::deque<ImBase *> result;
	auto space = ImGui::CalcTextSize( " " ).x;
	auto lines = SRString::split( str, '\n' );
	for ( auto &line : lines ) {
		float lineSpace = 0;
		while ( true ) {
			auto carret = line.find( '{' );
			if ( carret != std::string::npos &&
				 ( line.length() >= carret + 7 || line.length() >= carret + 9 ) ) {
				size_t colorLength = 0;
				if ( line.at( carret + 7 ) == '}' )
					colorLength = 6;
				else if ( line.at( carret + 9 ) == '}' )
					colorLength = 8;
				if ( colorLength ) {
					auto isColor = [&]() -> bool {
						for ( size_t i = carret + 1; line.at( i ) != '}'; ++i ) {
							if ( line.at( i ) >= '0' && line.at( i ) <= '9' ) continue;
							if ( line.at( i ) >= 'a' && line.at( i ) <= 'f' ) continue;
							if ( line.at( i ) >= 'A' && line.at( i ) <= 'F' ) continue;
							return false;
						}
						return true;
					};
					if ( isColor() ) {
						auto str = line.substr( 0, carret );
						if ( !str.empty() ) {
							result.push_back( new ImTextColored( str, clr ) );
							lineSpace += space;
						}
						auto color = line.substr( carret + 1, colorLength );
						clr = std::stoull( color, nullptr, 16 );
						if ( clr.alpha == 0 ) clr.alpha = 255;
						line = line.substr( carret + colorLength + 2 );
						if ( line.empty() ) break;
						if ( !str.empty() ) result.push_back( new ImSameLine() );
						if ( lineSpace ) {
							result.push_back( new ImDummy( 0, lineSpace ) );
							result.push_back( new ImSameLine() );
						}
					}
				}
			} else {
				if ( !line.empty() ) result.push_back( new ImTextColored( line, clr ) );
				break;
			}
		}
	}
	return result;
}

void ImTextColored::draw() {
	ImColor clr( color.red, color.green, color.blue, color.alpha );
	ImGui::TextColored( clr, "%s", text.data() );
	processEvent();
	processTooltip();
}
