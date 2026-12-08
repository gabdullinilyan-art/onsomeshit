#include "SRBaseHook.h"
#include <tlhelp32.h>
#include <stdexcept>

SRHook::SRBaseHook::SRBaseHook( size_t addr, size_t size )
	: address( reinterpret_cast<void *>( addr ) ), hook_size( size ) {
	if (address == nullptr)
		throw std::runtime_error("SRBaseHook ~> Invalid address");
	if ( hook_size < 5 ) throw std::runtime_error( "SRBaseHook ~> Invalid size" );
	// Создается RASM для наследников, а так же для валидации размера хука
	rasm = new CShortAsm();
	// Бекап оригинального кода
	originalCode = new uint8_t[hook_size];
	memsafe::copy(originalCode, address, hook_size);
	// Считаем примерный размер rasm кода. Меньше он быть не может!
	rasm_size = 0x7D +
				hook_size *
					2; // size на 2 множим, что бы в 2х местах создавать "пещеры" для оригинального кода
	/* Минимальный RASM код:
	 *
	 * // original code
	 *
	 * // Save registers
	 * mov [0x11223300], eax
	 * mov [0x11223301], ecx
	 * mov [0x11223302], edx
	 * mov [0x11223303], ebx
	 * mov [0x11223304], edi
	 * mov [0x11223305], esi
	 * mov [0x11223306], ebp
	 * mov [0x11223307], esp
	 *
	 * // Save flags
	 * pushfd
	 * pop eax
	 * mov [0x11223308], eax
	 *
	 * // Call hook
	 * mov ecx, 0x00000000 // hook this
	 * call 0x99883344 // private: hook::callback а из callback средствами SRBase будет дергаться все остальное
	 *
	 * // Load flags
	 * mov eax, [0x11223308]
	 * push eax
	 * popfd
	 *
	 * // Set default jmpout
	 * mov eax, 0x11223344			| nop nop nop nop nop // for call
	 * mov [0x66554477], eax		| nop nop nop nop nop // for call
	 *
	 * // Load registers
	 * mov eax, [0x11223300]
	 * mov ecx, [0x11223301]
	 * mov edx, [0x11223302]
	 * mov ebx, [0x11223303]
	 * mov edi, [0x11223304]
	 * mov esi, [0x11223305]
	 * mov ebp, [0x11223306]
	 * mov esp, [0x11223307]
	 *
	 * // original code
	 *
	 * jmp 0x11223344				| ret // for call */

	if ( originalCode[0] == 0xE9 || originalCode[hook_size - 5] == 0xE9 ||
		 ( originalCode[0] == 0x0F && originalCode[1] >= 0x81 && originalCode[1] <= 0x8F ) ||
		 ( hook_size > 5 && ( originalCode[hook_size - 6] == 0x0F && originalCode[hook_size - 5] >= 0x81 &&
							  originalCode[hook_size - 5] <= 0x8F ) ) )
		orig_pos = CodePos::after;
	else
		orig_pos = CodePos::before; // По умолчанию оригинальный код выполняется до хука
	validateCode = nullptr; // Кода валидации нет.
}

SRHook::SRBaseHook::~SRBaseHook() {
	deinitialize();
	delete[] originalCode;
	delete[] validateCode;
}

void SRHook::SRBaseHook::setCodePos( CodePos cp ) {
	if (cp == orig_pos)
		return;
	orig_pos = cp;
	insertOriginalBytes();
}

SRHook::CodePos SRHook::SRBaseHook::codePos() {
	return orig_pos;
}

void SRHook::SRBaseHook::setValidateCode( const uint8_t *validate ) {
	if (validateCode)
		delete[] validateCode;
	validateCode = new uint8_t[hook_size];
	::memcpy( validateCode, validate, hook_size );
}

size_t SRHook::SRBaseHook::tryToDetectSize( size_t address ) {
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

int SRHook::SRBaseHook::distance() {
	// Вычисляем дистанцию
	int rasm_pos = reinterpret_cast<int>(rasm->getAddr());
	int hook_pos = reinterpret_cast<int>(address);
	int distance = rasm_pos - hook_pos;
	if (distance < 0)
		distance *= -1;
	return distance;
}

void SRHook::SRBaseHook::insertOriginalBytes() {
	nopRegionInHook(codeOffset_before, hook_size);
	nopRegionInHook( codeOffset_after, hook_size );

	if ( orig_pos == CodePos::skip ) return;

	auto old = rasm->getWriteOffset();

	if ( orig_pos == CodePos::before )
		rasm->setWriteOffset(codeOffset_before);
	else rasm->setWriteOffset(codeOffset_after);

	auto pCode = reinterpret_cast<uint8_t *>( reinterpret_cast<size_t>( rasm->getAddr() ) +
											  rasm->getWriteOffset() );
	rasm->insert(originalCode, hook_size);

	auto modLongConversion = [this]( uint8_t *pCode, uint32_t cmdSize = 5 ) {
		union d {
			uint32_t value;
			uint8_t bytes[4];
			d( uint32_t v ) : value( v ) {}
			d() : value( 0 ) {}
		} v;
		v.bytes[0] = pCode[cmdSize - 4];
		v.bytes[1] = pCode[cmdSize - 3];
		v.bytes[2] = pCode[cmdSize - 2];
		v.bytes[3] = pCode[cmdSize - 1];
		uint32_t o_addr = v.value + ( reinterpret_cast<uint32_t>( address ) + cmdSize );
		if ( orig_pos == CodePos::before )
			v.value = o_addr - ( codeOffset_before + cmdSize );
		else
			v.value = o_addr - ( codeOffset_after + cmdSize );
		pCode[cmdSize - 4] = v.bytes[0];
		pCode[cmdSize - 3] = v.bytes[1];
		pCode[cmdSize - 2] = v.bytes[2];
		pCode[cmdSize - 1] = v.bytes[3];
	};
	auto modCode = [&modLongConversion]( uint8_t *pCode ) {
		if ( *pCode == 0xE9 || *pCode == 0xE8 ) // jmp|call
			modLongConversion( pCode );
		else if ( *pCode == 0x0F )
			if ( pCode[1] >= 0x81 && pCode[1] <= 0x8F ) modLongConversion( pCode, 6 );
	};

	modCode( pCode );
	if ( hook_size >= 10 ) {
		if ( pCode[hook_size - 5] == 0xE9 || pCode[hook_size - 5] == 0xE8 )
			modCode( pCode + hook_size - 5 );
		else
			modCode( pCode + hook_size - 6 );
	}

	rasm->setWriteOffset(old);
}

void SRHook::SRBaseHook::nopRegionInHook( uint32_t offset, size_t size ) {
	auto old = rasm->getWriteOffset();
	rasm->setWriteOffset(offset);
	for (size_t i = 0; i < size; ++i)
		rasm->nop();
	rasm->setWriteOffset(old);
}
