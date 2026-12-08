#ifndef SRBASEHOOK_H
#define SRBASEHOOK_H

#include "cshortasm.h"
#include "memsafe.h"

namespace SRHook {
	/// Позиция оригианльного кода в хуке
	enum class CodePos {
		/// Не выполнять оригинальный код
		skip = 0,
		/// Выполнять оригинальный код до хука
		before,
		/// Выполнять оригинальный код после хука
		after
	};

	/// Тип вызова
	enum class call_t : uint8_t {
		/// Соглашение cdecl, стек чистит вызывающая сторона
		ccall,
		/// Соглашение stdcall, стек чистит вызываемая сторона
		stdcall,
		/// Соглашение thiscall, стек чистит вызываемая сторона. В ECX/RCX передается указатель на объект
		thiscall
	};

	/**
	 * @brief Базовый класс хуков
	 * @details Только бекапит данные и инициализирует общие значения. Содержит абстрактные функции:
	 * insertOriginalBytes, initialize, deinitialize.
	 */
	class SRBaseHook {
	public:
		/**
		 * @brief Конструктор
		 * @details Проверяет валидность данных, инициализирует начальные значения и бекапит оригинальный код.
		 * @param addr Адрес на который будет установлен хук
		 * @param size Длина хука (не менее 5)
		 */
		SRBaseHook( size_t addr, size_t size = 5 );
		/**
		 * @brief Деструктор
		 * @details RASM останется висеть в памяти после удаления хука, если установленно несколько хуков, а
		 * данный хук не последний.
		 */
		virtual ~SRBaseHook();

		/**
		 * @brief Устанавливает позицию оригинального кода
		 * @details Можно изменять даже когда хук установлен и включен
		 * @param cp Позиция оригинального кода
		 */
		virtual void setCodePos( CodePos cp );
		/**
		 * @brief Возвращает текущую позицию оригинального кода
		 * @return Позиция оригинального кода
		 */
		virtual CodePos codePos();

		/**
		 * @brief Указывает валидный код
		 * @details Этот код служит для проверки наличия других хуков
		 * @param validate валидный код без хуков. Размер должен соответствовать размеру хука
		 */
		virtual void setValidateCode( const uint8_t *validate ); // TODO: возможно он не нужен


		/**
		 * @brief Автоматическое определение размера хука
		 * @details Решение основывается только на основе первого опкода по указанному адресу. Если размер
		 * данного опкодаменее 5 байт, или опкод не задан в функции, результат будет 0
		 * @param address Адрес хука
		 * @return Размер хука
		 */
		static size_t tryToDetectSize( size_t address );

	protected:
		/// Runtime assembler
		CShortAsm *rasm;
		/// Адрес хука
		void *address;
		/// Размер хука
		size_t hook_size;
		/// Позиция оригинального кода
		CodePos orig_pos;
		/// Размер RASM кода. Этот размер оценочный, высчитывается до создания asm кода
		size_t rasm_size;

		/// Оригинальный код
		uint8_t *originalCode;

		/// Тоже оригинальный код, но "чистый", полученый от пользователя.
		uint8_t *validateCode;

		/// Смещение до оригинального кода выполняемого до хука
		uint32_t codeOffset_before;
		/// Смещение до оригинального кода выполняемого после хука
		uint32_t codeOffset_after;


		/**
		 * @brief Возвращает дистанцию от кода RASM до места установки хука
		 * @return Дистанция в байтах
		 */
		virtual int distance();

		/**
		 * @brief Вставляет оригинальный код в хук
		 * @details На основе orig_pos создает модифицированный код и вставляет его в rasm по смещению
		 * codeOffset_before или codeOffset_after
		 */
		virtual void insertOriginalBytes();

		/**
		 * @brief Нопит ригион кода в хуке
		 * @param offset Смещение от начала хука
		 * @param size Размер региона
		 */
		virtual void nopRegionInHook( uint32_t offset, size_t size );

		/**
		 * @brief Выполняет инициализацию хука
		 * @details Устанавливает хук и заполняет rasm
		 */
		virtual void initialize() = 0;
		/**
		 * @brief Выполняет деинициализацию
		 * @details отключает хук и, если других хуков нет удаляет rasm и снимает хук
		 */
		virtual void deinitialize() = 0;
	};
} // namespace SRHook

#endif // SRBASEHOOK_H
