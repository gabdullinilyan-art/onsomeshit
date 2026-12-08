#include "XFUpdater.h"
#include <sstream>
#include <deque>
#include <windows.h>
#include <wininet.h>

XFUpdater::XFUpdater( const std::string_view &url, size_t threadId, size_t lastUpdate, size_t timeOffset )
{
	_url = url;
	_threadId = threadId;
	_lastUpdate = lastUpdate;
	_timeOffset = timeOffset;
	_result = eXFUpdater::not_updated;
	_thread = nullptr;
	tryCheck();
}

XFUpdater::~XFUpdater()
{
	killThread();
}

void XFUpdater::changeUrl( const std::string_view &url )
{
	killThread();
	_url = url;
}

void XFUpdater::changeThreadId( size_t threadId, size_t lastUpdate )
{
	killThread();
	_threadId = threadId;
	_lastUpdate = lastUpdate;
}

void XFUpdater::changeTimeOffset(size_t timeOffset )
{
	killThread();
	_timeOffset = timeOffset;
}

eXFUpdater XFUpdater::result()
{
	return _result;
}

void XFUpdater::tryCheck()
{
	killThread();
	_result = eXFUpdater::checking;
	_thread = new std::thread([]( const std::string_view &addr, size_t id, size_t timestamp, std::atomic<eXFUpdater> &result, bool https = true ){
		HINTERNET hInternet = nullptr, hConnect = nullptr, hRequest = nullptr;
		hInternet = InternetOpenA( nullptr, INTERNET_OPEN_TYPE_DIRECT, nullptr, nullptr, 0 );
		if ( !hInternet ){
			result = eXFUpdater::not_updated;
			return;
		}

		hConnect = InternetConnectA( hInternet, addr.data(),
									 ( https ? INTERNET_DEFAULT_HTTPS_PORT : INTERNET_DEFAULT_HTTP_PORT ),
									 nullptr, nullptr, INTERNET_SERVICE_HTTP, 0, 0 );
		if ( !hConnect ) {
			result = eXFUpdater::not_updated;
			InternetCloseHandle( hInternet );
			return;
		}

		LPCSTR accept[2] = { "*/*", nullptr };
		hRequest		 = HttpOpenRequestA(
			hConnect, "GET", ("/threads/" + std::to_string(id) + "/").data(), nullptr, nullptr, accept,
			( https ? INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE : INTERNET_FLAG_NO_CACHE_WRITE ), 0 );
		if ( !hRequest ) {
			result = eXFUpdater::not_updated;
			InternetCloseHandle( hConnect );
			InternetCloseHandle( hInternet );
			return;
		}

		std::string respone;
		if ( HttpSendRequestA( hRequest, nullptr, 0, nullptr, 0 ) ) {
			char *buf = new char[4096 * 1024];
			DWORD dwBytesRead;
			if ( InternetReadFile( hRequest, buf, (4096 * 1024) - 1, &dwBytesRead ) ) {
				buf[dwBytesRead] = 0;
				respone			 = buf;
			}
			delete[] buf;
		}

		InternetCloseHandle( hRequest );
		InternetCloseHandle( hConnect );
		InternetCloseHandle( hInternet );

		auto string_split = [](const std::string &str, char delimeter){
			std::stringstream   ss( str );
			std::string			item;
			std::deque< std::string > splittedStrings;
			while ( std::getline( ss, item, delimeter ) ) {
				splittedStrings.push_back( item );
			}
			return splittedStrings;
		};

		auto strings = string_split(respone, '\n');
		bool inBlockWithTime = false;
		for (auto &str : strings){
			size_t pos = std::string::npos;
			if (!inBlockWithTime){
				pos = str.find("message-lastEdit");
				if (pos != std::string::npos)
					inBlockWithTime = true;
			} else {
				pos = str.find("data-time=\"");
				if (pos != std::string::npos){
					auto endpos = str.find("\"", pos + strlen("data-time=\""));
					if (endpos == std::string::npos)
						continue;

					auto sstr = str.substr(pos + strlen("data-time=\""), endpos - (pos + strlen("data-time=\"")));
					auto new_ts = std::stoull(sstr);
					if (timestamp < new_ts)
						result = eXFUpdater::updated;
					else
						result = eXFUpdater::not_updated;
					return;
				}
			}
		}
		result = eXFUpdater::not_updated;
	}, std::ref(_url), _threadId, _lastUpdate + _timeOffset, std::ref(_result), true);
}

void XFUpdater::killThread()
{
	if ( _thread && _result == eXFUpdater::checking ){
		_result = eXFUpdater::not_updated;
		_thread->join();
		delete _thread;
		_thread = nullptr;
	}
}
