#ifndef SRSignal_H
#define SRSignal_H

#include <deque>
#include <list>
#include <functional>
#include <tuple>
#include <algorithm>
#include <mutex>

#ifdef WITH_BOOST_CORO
#include <variant>
#include <chrono>
#include <boost/coroutine2/all.hpp>
using wait_t = boost::coroutines2::coroutine<size_t>::push_type &;
#endif

template<typename... Args> class SRSignal {
	struct slot_s {
#ifdef WITH_BOOST_CORO
		std::variant<std::function<void( Args... )>, std::function<void( wait_t, Args... )>> func;
		boost::coroutines2::coroutine<size_t>::pull_type *coro = nullptr;
		std::chrono::system_clock::time_point wait_to;
#else
		std::function<void( Args... )> func;
#endif
		bool use_coro = false;
	};
	std::deque<slot_s> _slots;
	std::list<size_t> _empty;
	std::mutex mtx;

public:
	size_t connect( const std::function<void( Args... )> &func ) {
		std::lock_guard lock( mtx );
		slot_s slot;
		slot.func = func;
		slot.use_coro = false;
		if ( !_empty.empty() ) {
			auto id = _empty.front();
			_empty.pop_front();
			_slots[id] = slot;
			return id;
		}
		_slots.push_back( slot );
		return _slots.size() - 1;
	}
	template <class C> size_t connect( C *obj, void ( C::*func )( Args... ) ) {
		auto lambda = [obj, func]( Args... args ) { ( obj->*func )( args... ); };
		return connect( lambda );
	}
#ifdef WITH_BOOST_CORO
	size_t connect( const std::function<void( wait_t, Args... )> &func ) {
		std::lock_guard lock( mtx );
		slot_s slot;
		slot.func = func;
		slot.coro = nullptr;
		slot.wait_to = std::chrono::system_clock::now();
		slot.use_coro = true;
		if ( !_empty.empty() ) {
			auto id = _empty.front();
			_empty.pop_front();
			_slots[id] = slot;
			return id;
		}
		_slots.push_back( slot );
		return _slots.size() - 1;
	}
	template<class C> size_t connect( C *obj, void ( C::*func )( wait_t, Args... ) ) {
		return connect( obj, func );
	}
#endif

	void disconnect( size_t id ) {
		std::lock_guard lock( mtx );
		if ( std::find( _empty.begin(), _empty.end(), id ) != _empty.end() )
			return;
		if ( id == _slots.size() - 1 ) {
			_slots.pop_back();
			return;
		}
		if ( id >= _slots.size() ) return;
		_slots[id].func = []( Args... ) {};
		_empty.push_back( id );
	}

	size_t operator+=( const std::function<void( Args... )> &func ) {
		return connect( func );
	}
	template<class C> size_t operator+=( const std::tuple<C *, void ( C::* )( Args... )> &method ) {
		auto [obj, func] = method;
		return connect( obj, func );
	}
#ifdef WITH_BOOST_CORO
	size_t operator+=( const std::function<void( wait_t, Args... )> &func ) {
		return connect( func );
	}
	template<class C> size_t operator+=( const std::tuple<C *, void ( C::* )( wait_t, Args... )> &method ) {
		auto [obj, func] = method;
		return connect( obj, func );
	}
#endif
	void operator-=( size_t id ) { disconnect( id ); }
	void operator()( Args... args ) {
		for ( auto &slot : _slots ) {
#ifdef WITH_BOOST_CORO
			if ( slot.use_coro ) {
				if ( slot.wait_to > std::chrono::system_clock::now() ) continue;
				if ( slot.coro == nullptr || slot.coro->operator!() ) {
					if ( slot.coro != nullptr ) delete slot.coro;
					auto func = std::get<std::function<void( wait_t, Args... )>>( slot.func );
					auto func_coro = [func, &args...]( wait_t wait ) { return func( wait, args... ); };
					slot.coro = new boost::coroutines2::coroutine<size_t>::pull_type( func_coro );
				} else
					slot.coro->operator()();
				if ( slot.coro->operator bool() )
					slot.wait_to = std::chrono::system_clock::now() +
								   std::chrono::milliseconds( slot.coro->get() );
			} else
				std::get<std::function<void( Args... )>>( slot.func )( args... );
#else
			slot.func( args... );
#endif
		}
	}
};

#endif // SRSignal_H
