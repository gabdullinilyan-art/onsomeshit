#ifndef SRSTRING_H
#define SRSTRING_H

#include <deque>
#include <string>
#include <string_view>
#include <algorithm>
#include <sstream>
#include <cstring>
#include <locale>
#include <codecvt>
#include <windows.h>

template<typename TChar> class SRStringBase {
public:
	template<typename... Args>
	static std::basic_string<TChar> sprintf( std::basic_string_view<TChar> format, Args... args ) {
		size_t size = snprintf( nullptr, 0, format.data(), args... ) + 1;
		auto buf = std::make_unique<char[]>( size );
		snprintf( buf.get(), size, format.data(), args... );
		return std::basic_string<TChar>( buf.get() );
	}

	template<typename... Args>
	static std::basic_string<TChar> format( std::basic_string_view<TChar> format, Args... args ) {
		return sprintf( format, args... );
	}

	static void toUpper( std::basic_string<TChar> &str ) {
		std::transform( str.begin(), str.end(), str.begin(), ::toupper );
	}
	static void toLower( std::basic_string<TChar> &str ) {
		std::transform( str.begin(), str.end(), str.begin(), ::tolower );
	}

	static std::deque<std::basic_string<TChar>> split( const std::basic_string<TChar> &str, TChar delimeter ) {
		std::basic_stringstream<TChar> ss( str );
		std::basic_string<TChar> item;
		std::deque<std::basic_string<TChar>> splittedStrings;
		while ( std::getline( ss, item, delimeter ) ) {
			splittedStrings.push_back( item );
		}
		return splittedStrings;
	}

	static std::wstring Ansi2Unicode( const char *str ) {
		std::wstring_convert< std::codecvt_utf8_utf16< wchar_t > > converter;
		return converter.from_bytes( str );
	}
	static std::string Unicode2Ansi( const wchar_t *str ) {
		std::wstring_convert< std::codecvt_utf8_utf16< wchar_t > > converter;
		return converter.to_bytes( str );
	}
};

using SRString = SRStringBase<char>;
using SRWString = SRStringBase<wchar_t>;

#endif // SRSTRING_H
