#include "base.h"
#include <cmath>
#define M_PI 3.14159

std::deque< MODULEENTRY32 > getModuleList() {
	std::deque< MODULEENTRY32 > result;
	auto						snap = CreateToolhelp32Snapshot( TH32CS_SNAPMODULE, GetCurrentProcessId() );
	MODULEENTRY32				me;
	if ( Module32First( snap, &me ) ) {
		do {
			result.push_back( me );
		} while ( Module32Next( snap, &me ) );
	}
	return result;
}

POINT CalcBarycenter( const std::deque< POINT > &points ) {
	POINT result{0, 0};
	float S = 0.0f;

	if ( points.size() < 3 ) {
		result.x = points.front().x + ( ( points.front().x - points.back().x ) / 2 );
		result.y = points.front().y + ( ( points.front().y - points.back().y ) / 2 );
		return result;
	}

	for ( int i = 0; i < points.size() - 1; ++i ) {
		float mul = points[i].x * points[i + 1].y - points[i + 1].x * points[i].y;
		result.x += mul * ( points[i].x + points[i + 1].x );
		result.y += mul * ( points[i].y + points[i + 1].y );
		S += mul;
	}

	result.x /= ( S * 3 );
	result.y /= ( S * 3 );
	return result;
}
