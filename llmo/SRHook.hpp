#ifndef SRHOOK_HPP
#define SRHOOK_HPP

// C++17
#include <atomic>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
// https://gitlab.com/SR_team/SRSignal
#include <SRSignal.hpp>
// This project
#include <SRAllocator.h>
#include <fn2void.hpp>
#include <memsafe.h> // winonly!

namespace SRHook {
	struct CPU {
		size_t EAX;
		size_t ECX;
		size_t EDX;
		size_t EBX;
		size_t ESP;
		size_t EBP;
		size_t ESI;
		size_t EDI;
		union {
			struct {
				union {
					struct {
						uint8_t CF : 1;
						uint8_t RESERVE1 : 1;
						uint8_t PF : 1;
						uint8_t RESERVE3 : 1;
						uint8_t AF : 1;
						uint8_t RESERVE5 : 1;
						uint8_t ZF : 1;
						uint8_t SF : 1;

						uint8_t TF : 1;
						uint8_t IF : 1;
						uint8_t DF : 1;
						uint8_t OF : 1;
						uint8_t IOPL : 2;
						uint8_t NT : 1;
						uint8_t RESERVE15 : 1;
					};
					uint16_t FLAGS;
				};

				uint8_t RF : 1;
				uint8_t VM : 1;
				uint8_t AC : 1;
				uint8_t VIF : 1;
				uint8_t VIP : 1;
				uint8_t ID : 1;
				uint8_t RESERVE22 : 2;

				uint8_t RESERVE24;
			};
			size_t EFLAGS;
		};
	};

	template<typename... Args> class Hook {
		enum class CallingStage { wait = 0, before, after, install, remove };

		size_t addr;
		ssize_t size;
		std::string module;

		SRSignal<Hook<Args...> *, Args &...> onBeforeFull;
		SRSignal<Hook<Args...> *, Args &...> onAfterFull;

		SRSignal<CPU &, Args &...> onBeforeDetail;
		SRSignal<CPU &, Args &...> onAfterDetail;

		SRSignal<Args &...> onBeforeDefault;
		SRSignal<Args &...> onAfterDefault;

		SRSignal<> onBeforeShort;
		SRSignal<> onAfterShort;

		template<bool before> struct OperatorsBase {
			friend Hook<Args...>;
			OperatorsBase( Hook<Args...> *hook ) : hook( hook ) {}

			size_t operator+=( const std::function<void( Hook<Args...> *, Args &... )> &func ) {
				if constexpr ( before )
					return hook->onBeforeFull += func;
				else
					return hook->onAfterFull += func;
			}
			template<class C>
			size_t operator+=( const std::tuple<C *, void ( C::* )( Hook<Args...> *, Args &... )> &method ) {
				if constexpr ( before )
					return hook->onBeforeFull += method;
				else
					return hook->onAfterFull += method;
			}
			size_t operator+=( const std::function<void( CPU &, Args &... )> &func ) {
				if constexpr ( before )
					return hook->onBeforeDetail += func;
				else
					return hook->onAfterDetail += func;
			}
			template<class C>
			size_t operator+=( const std::tuple<C *, void ( C::* )( CPU &, Args &... )> &method ) {
				if constexpr ( before )
					return hook->onBeforeDetail += method;
				else
					return hook->onAfterDetail += method;
			}
			size_t operator+=( const std::function<void( Args &... )> &func ) {
				if constexpr ( before )
					return hook->onBeforeDefault += func;
				else
					return hook->onAfterDefault += func;
			}
			template<class C> size_t operator+=( const std::tuple<C *, void ( C::* )( Args &... )> &method ) {
				if constexpr ( before )
					return hook->onBeforeDefault += method;
				else
					return hook->onAfterDefault += method;
			}

		protected:
			Hook<Args...> *hook;
		};
		template<bool before> struct Operators : public OperatorsBase<before> {
			friend Hook<Args...>;
			Operators( Hook<Args...> *hook ) : OperatorsBase<before>( hook ) {}

			using OperatorsBase<before>::operator+=;

			size_t operator+=( const std::function<void()> &func ) {
				if constexpr ( before )
					return OperatorsBase<before>::hook->onBeforeShort += func;
				else
					return OperatorsBase<before>::hook->onAfterShort += func;
			}
			template<class C> size_t operator+=( const std::tuple<C *, void ( C::* )()> &method ) {
				if constexpr ( before )
					return OperatorsBase<before>::hook->onBeforeShort += method;
				else
					return OperatorsBase<before>::hook->onAfterShort += method;
			}
		};

	public:
		Hook( size_t addr, ssize_t size, std::string_view module = "" )
			: addr( addr ), size( size ), module( module ), onBefore( this ), onAfter( this ) {}
		Hook( size_t addr, std::string_view module = "" ) : Hook( addr, -1, module ) {}
		virtual ~Hook() {
			while ( stage != CallingStage::wait )
				;
			remove();
			if ( originalCode ) Allocator::dealloc( originalCode );
			if ( !hooked && code ) Allocator::dealloc( code );
		}

		virtual bool changeHook( size_t addr, ssize_t size, std::string_view module = "" ) {
			if ( hooked ) return false;
			if ( originalCode ) Allocator::dealloc( originalCode );
			if ( code ) {
				Allocator::dealloc( code );
				codeAllocated = 0;
			}
			this->addr = addr;
			this->size = size;
			this->module = module;
			return true;
		}
		virtual bool changeHook( size_t addr, std::string_view module = "" ) {
			return changeHook( addr, -1, module );
		}

		virtual bool changeAddr( size_t addr ) { return changeHook( addr, size, module ); }
		virtual bool changeSize( size_t size ) { return changeHook( addr, size, module ); }
		virtual bool changeModule( std::string_view module ) { return changeHook( addr, size, module ); }

		std::conditional_t<sizeof...( Args ) != 0, Operators<true>, OperatorsBase<true>> onBefore;
		std::conditional_t<sizeof...( Args ) != 0, Operators<false>, OperatorsBase<false>> onAfter;

		virtual bool skipOriginal() {
			if ( stage != CallingStage::before ) return false;
			skip = true;
			return true;
		}

		virtual void changeRetAddr( size_t out ) { retAddr = out; }

		CPU cpu;

		virtual bool install( ssize_t stackOffsetBefore = 0, ssize_t stackOffsetAfter = 0 ) {
			if ( stage != CallingStage::wait ) return false;
			stage = CallingStage::install;
			codeLength = 0;

			// Копирование оригинального кода в класс
			if ( originalCode == nullptr ) {
				originalAddr = addr;
				if ( !module.empty() ) {
#ifdef WIN32
					auto mod = GetModuleHandleA( module.data() );
					if ( mod == nullptr || mod == INVALID_HANDLE_VALUE ) {
						Allocator::dealloc( code );
						stage = CallingStage::wait;
						return false;
					}
					originalAddr += (size_t)mod;
#else
					Allocator::dealloc( code );
					stage = CallingStage::wait;
					return false;
#endif
				}
				if ( size == -1 ) size = tryToDetectSize( originalAddr );
				if ( !size ) {
					Allocator::dealloc( code );
					return false;
				}
				originalCode = Allocator::alloc<uint8_t>( size );
				memsafe::copy( originalCode, (void *)originalAddr, size );
			}

			// Копирование EAX в класс
			pusha<uint8_t>( 0xA3, &cpu.EAX );
			// Перемещение адреса возврата в класс (обязательно до копирования ESP)
			pusha<uint8_t, uint8_t>( 0x58, 0xA3, &retAddr );
			// Копирование остальных регистров в класс
			pusha<uint8_t, uint8_t>( 0x89, 0x0D, &cpu.ECX );
			pusha<uint8_t, uint8_t>( 0x89, 0x15, &cpu.EDX );
			pusha<uint8_t, uint8_t>( 0x89, 0x1D, &cpu.EBX );
			pusha<uint8_t, uint8_t>( 0x89, 0x25, &cpu.ESP );
			pusha<uint8_t, uint8_t>( 0x89, 0x2D, &cpu.EBP );
			pusha<uint8_t, uint8_t>( 0x89, 0x35, &cpu.ESI );
			pusha<uint8_t, uint8_t>( 0x89, 0x3D, &cpu.EDI );
			// Копирование флагов в класс
			pusha<uint8_t, uint8_t, uint8_t>( 0x9C, 0x58, 0xA3, &cpu.EFLAGS );

			// Копирование аргументов со стека
			for ( int i = sizeof...( Args ) - 1; i >= 0; --i ) {
				pusha<uint8_t, uint8_t>( 0x89, 0xE2 ); // mov edx, esp
				pusha<uint8_t, uint8_t>(
					0x81, 0xC2, stackOffsetBefore + ( sizeof...( Args ) - 1 ) * 4 ); // add edx, offset
				push<uint8_t>( 0x52 );												 // push edx
			}
			// Вызов обработчика перед оригинальным кодом
			pusha<uint8_t>( 0xB9, (uint32_t)this ); // mov ecx, this
			//			auto relAddr = getRelAddr( (size_t)code + codeLength, (size_t)fn2void(
			//&Hook<Args...>::before ) ); 			pusha<uint8_t>( 0xE8, relAddr ); // call before
			pusha<uint8_t>( 0xB8, (size_t)fn2void( &Hook<Args...>::before ) );
			pusha<uint8_t, uint8_t>( 0xFF, 0xD0 );

			// Пропуск оригинального кода
			pusha<uint8_t, uint8_t>( 0x85, 0xC0 );			   // test eax, eax
			pusha<uint8_t, uint8_t>( 0x0F, 0x85, 108 + size ); // jnz j_after

			// Восстановление флагов из класса
			pusha<uint8_t>( 0xA1, &cpu.EFLAGS );
			pusha<uint8_t, uint8_t>( 0x50, 0x9D );
			// Восстановление регистров из класса
			pusha<uint8_t>( 0xA1, &cpu.EAX );
			pusha<uint8_t, uint8_t>( 0x8B, 0x0D, &cpu.ECX );
			pusha<uint8_t, uint8_t>( 0x8B, 0x15, &cpu.EDX );
			pusha<uint8_t, uint8_t>( 0x8B, 0x1D, &cpu.EBX );
			pusha<uint8_t, uint8_t>( 0x8B, 0x25, &cpu.ESP );
			pusha<uint8_t, uint8_t>( 0x8B, 0x2D, &cpu.EBP );
			pusha<uint8_t, uint8_t>( 0x8B, 0x35, &cpu.ESI );
			pusha<uint8_t, uint8_t>( 0x8B, 0x3D, &cpu.EDI );

			// оригинальный код
			if ( !pushOriginal() ) {
				stage = CallingStage::wait;
				return false;
			}

			// Копирование регистров в класс
			pusha<uint8_t>( 0xA3, &cpu.EAX );
			pusha<uint8_t, uint8_t>( 0x89, 0x0D, &cpu.ECX );
			pusha<uint8_t, uint8_t>( 0x89, 0x15, &cpu.EDX );
			pusha<uint8_t, uint8_t>( 0x89, 0x1D, &cpu.EBX );
			pusha<uint8_t, uint8_t>( 0x89, 0x25, &cpu.ESP );
			pusha<uint8_t, uint8_t>( 0x89, 0x2D, &cpu.EBP );
			pusha<uint8_t, uint8_t>( 0x89, 0x35, &cpu.ESI );
			pusha<uint8_t, uint8_t>( 0x89, 0x3D, &cpu.EDI );
			// Копирование флагов в класс
			pusha<uint8_t, uint8_t, uint8_t>( 0x9C, 0x58, 0xA3, &cpu.EFLAGS );

			// j_after
			// Копирование аргументов со стека
			for ( int i = sizeof...( Args ) - 1; i >= 0; --i ) {
				pusha<uint8_t, uint8_t>( 0x89, 0xE2 ); // mov edx, esp
				pusha<uint8_t, uint8_t>(
					0x81, 0xC2, stackOffsetAfter + ( sizeof...( Args ) - 1 ) * 4 ); // add edx, offset
				push<uint8_t>( 0x52 );												// push edx
			}
			// Вызов обработчика после оригинального кода
			pusha<uint8_t>( 0xB9, (uint32_t)this ); // mov ecx, this
			//			relAddr = getRelAddr( (size_t)code + codeLength, (size_t)fn2void(
			//&Hook<Args...>::after
			//)
			//); 			pusha<uint8_t>( 0xE8, relAddr ); // call after
			pusha<uint8_t>( 0xB8, (size_t)fn2void( &Hook<Args...>::after ) );
			pusha<uint8_t, uint8_t>( 0xFF, 0xD0 );

			// Восстановление флагов из класса
			pusha<uint8_t>( 0xA1, &cpu.EFLAGS );
			pusha<uint8_t, uint8_t>( 0x50, 0x9D );
			// Восстановление регистров из класса
			pusha<uint8_t, uint8_t>( 0x8B, 0x3D, &cpu.EDI );
			pusha<uint8_t, uint8_t>( 0x8B, 0x35, &cpu.ESI );
			pusha<uint8_t, uint8_t>( 0x8B, 0x2D, &cpu.EBP );
			pusha<uint8_t, uint8_t>( 0x8B, 0x25, &cpu.ESP );
			pusha<uint8_t, uint8_t>( 0x8B, 0x1D, &cpu.EBX );
			pusha<uint8_t, uint8_t>( 0x8B, 0x15, &cpu.EDX );
			pusha<uint8_t, uint8_t>( 0x8B, 0x0D, &cpu.ECX );
			// Восстановление адреса возврата из класса
			pusha<uint8_t>( 0xA1, &retAddr ); // mov eax, retAddr
			push<uint8_t>( 0x50 );			  // push eax
			// Восстановление EAX из класса
			pusha<uint8_t>( 0xA1, &cpu.EAX );

			// Выход из хука
			push<uint8_t>( 0xC3 ); // ret

			// Вход в хук
			if ( !hooked ) {
				auto relAddr = getRelAddr( originalAddr, (size_t)code );
				memsafe::write<uint8_t>( (void *)originalAddr, 0xE8 );
				memsafe::write<size_t>( (void *)( originalAddr + 1 ), relAddr );
				if ( size > 5 ) memsafe::set( (void *)( originalAddr + 5 ), 0x90, size - 5 );
				hooked = true;
			}

			stage = CallingStage::wait;
			return true;
		}

		virtual bool remove() {
			if ( stage != CallingStage::wait ) return false;
			if ( !hooked ) return false;
			if ( originalCode == nullptr ) return false;
			if ( code == nullptr ) return false;
			stage = CallingStage::remove;
			static size_t *EAX = nullptr;
			static size_t *raddr = nullptr;

			if ( memsafe::read<uint8_t>( (void *)originalAddr ) == 0xE8 ) {
				auto rel = memsafe::read<size_t>( (void *)( originalAddr + 1 ) );
				auto dest = getDestAddr( originalAddr, rel );
				if ( dest == (size_t)code ) {
					memsafe::copy( (void *)originalAddr, originalCode, size );
					hooked = false;
					if ( EAX ) {
						delete EAX;
						EAX = nullptr;
					}
					if ( raddr ) {
						delete raddr;
						raddr = nullptr;
					}
					stage = CallingStage::wait;
					return true;
				} else {
					EAX = new size_t;
					raddr = new size_t;
				}
			} else {
				EAX = new size_t;
				raddr = new size_t;
			}

			codeLength = 0;

			// Копирование EAX в класс
			pusha<uint8_t>( 0xA3, EAX );
			// Перемещение адреса возврата в класс (обязательно до копирования ESP)
			pusha<uint8_t, uint8_t>( 0x58, 0xA3, raddr );
			// Восстановление EAX из класса
			pusha<uint8_t>( 0xA1, EAX );

			// оригинальный код
			if ( !pushOriginal() ) {
				stage = CallingStage::wait;
				return false;
			}

			// Копирование EAX в класс
			pusha<uint8_t>( 0xA3, EAX );
			// Восстановление адреса возврата из класса
			pusha<uint8_t>( 0xA1, raddr ); // mov eax, retAddr
			push<uint8_t>( 0x50 );		   // push eax
			// Восстановление EAX из класса
			pusha<uint8_t>( 0xA1, EAX );

			push<uint8_t>( 0xC3 ); // ret

			stage = CallingStage::wait;
			return true;
		}

		/**
		 * @brief Автоматическое определение размера хука
		 * @details Решение основывается только на основе первого опкода по указанному адресу. Если размер
		 * данного опкодаменее 5 байт, или опкод не задан в функции, результат будет 0
		 * @param address Адрес хука
		 * @return Размер хука
		 */
		static size_t tryToDetectSize( size_t address ) {
			auto pCode = reinterpret_cast<uint8_t *>( address );
			switch ( *pCode ) {
				case 0xE8:
					[[fallthrough]];
				case 0xE9:
					[[fallthrough]];
				case 0xA3:
					[[fallthrough]];
				case 0xA1:
					[[fallthrough]];
				case 0xA0:
					[[fallthrough]];
				case 0xA2:
					[[fallthrough]];
				case 0xA9:
					[[fallthrough]];
				case 0xB8:
					[[fallthrough]];
				case 0xB9:
					[[fallthrough]];
				case 0xBA:
					[[fallthrough]];
				case 0xBB:
					[[fallthrough]];
				case 0xBD:
					[[fallthrough]];
				case 0xBE:
					[[fallthrough]];
				case 0xBF:
					[[fallthrough]];
				case 0xBC:
					[[fallthrough]];
				case 0x35:
					[[fallthrough]];
				case 0x3D:
					[[fallthrough]];
				case 0x0D:
					[[fallthrough]];
				case 0x15:
					[[fallthrough]];
				case 0x1D:
					[[fallthrough]];
				case 0x25:
					[[fallthrough]];
				case 0x2D:
					[[fallthrough]];
				case 0x68:
					[[fallthrough]];
				case 0x05:
					return 5;
				case 0x89:
					[[fallthrough]];
				case 0x8B:
					[[fallthrough]];
				case 0x69:
					[[fallthrough]];
				case 0x81:
					[[fallthrough]];
				case 0xC7:
					[[fallthrough]];
				case 0xF7:
					[[fallthrough]];
				case 0x0F:
					return 6;
				case 0xEA:
					[[fallthrough]];
				case 0x9A:
					return 7;
				default:
					return 0;
			}
		}
		static ssize_t getRelAddr( ssize_t from, ssize_t to, size_t opLen = 5 ) {
			return to - ( from + opLen );
		}
		static ssize_t getDestAddr( ssize_t from, ssize_t relAddr, size_t opLen = 5 ) {
			return relAddr + ( from + opLen );
		}

	protected:
		bool skip;
		std::atomic<CallingStage> stage = CallingStage::wait;
		bool before( Args &... args ) {
			stage = CallingStage::before;
			skip = false;
			onBeforeFull( this, args... );
			onBeforeDetail( cpu, args... );
			onBeforeDefault( args... );
			onBeforeShort();
			return skip;
		}
		void after( Args &... args ) {
			stage = CallingStage::after;
			onAfterFull( this, args... );
			onAfterDetail( cpu, args... );
			onAfterDefault( args... );
			onAfterShort();
			stage = CallingStage::wait;
		}

	private:
		size_t originalAddr;
		uint8_t *originalCode = nullptr;

		size_t codeLength = 0;
		size_t codeAllocated = 0;
		uint8_t *code = nullptr;

		size_t retAddr;

		bool hooked = false;

		void push( uint8_t *data, size_t length ) {
			if ( length + codeLength >= codeAllocated ) alloc();
			for ( int i = 0; i < length; ++i ) code[codeLength++] = data[i];
		}

		template<typename T> void push( const T &value ) {
			if ( sizeof( T ) + codeLength >= codeAllocated ) alloc();
			if constexpr ( sizeof( T ) > 1 ) {
				union _ {
					_( T value ) : value( value ) {}
					T value;
					uint8_t bytes[sizeof( T )];
				} dec( value );
				for ( int i = 0; i < sizeof( T ); ++i ) code[codeLength++] = dec.bytes[i];
			} else
				code[codeLength++] = (uint8_t)value;
		}

		template<typename T, typename... Ts> void pusha( T value, Ts... values ) {
			push( value );
			if constexpr ( sizeof...( Ts ) > 1 )
				pusha( values... );
			else
				push( values... );
		}

		bool pushOriginal() {
			// Вставка оригинального кода
			push( originalCode, size );
			// Модификация оригинального кода
			auto firstOpcode = originalCode[0]; // NOTE: Только первый опкод, потому что в последним может
			// быть не опкод, а операнд одного из опкодов
			if ( firstOpcode == 0xE8 || firstOpcode == 0xE9 || firstOpcode == 0x0F ) {
				if ( firstOpcode == 0x0F ) {
					firstOpcode = originalCode[1];
					if ( firstOpcode >= 0x81 && firstOpcode <= 0x8F ) {
						auto dest = getDestAddr( originalAddr, *(size_t *)&originalCode[2], 6 );
						auto rel = getRelAddr( (size_t)&code[codeLength - size], dest, 6 );
						*(size_t *)&code[codeLength - ( size - 2 )] = rel;
					}
				} else {
					auto dest = getDestAddr( originalAddr, *(size_t *)&originalCode[1] );
					auto rel = getRelAddr( (size_t)&code[codeLength - size], dest );
					*(size_t *)&code[codeLength - ( size - 1 )] = rel;
				}
			}
			return true;
		}

		void alloc() {
			// FIXME: Не обрабатывается ошибка нехватки памяти
			if ( code == nullptr ) {
				codeAllocated = 257 + size;
				code = Allocator::alloc<uint8_t>( codeAllocated );
			} else {
				codeAllocated *= 2;
				code = Allocator::realloc<uint8_t>( code, codeAllocated );
			}
		}
	};

	template<typename... Args>
	void make_for( Hook<Args...> *&hook, size_t addr, size_t size, std::string_view module = "" ) {
		hook = new Hook<Args...>( addr, size, module );
	}
	template<typename... Args>
	void make_for( Hook<Args...> *&hook, size_t addr, std::string_view module = "" ) {
		hook = new Hook<Args...>( addr, module );
	}
} // namespace SRHook

#endif // SRHOOK_HPP
