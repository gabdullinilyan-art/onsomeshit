#ifndef SRLOOPS_H
#define SRLOOPS_H

#include "../llmo/ccallhook.h"
#include "SRKeys.h"
#include <SRHookVtableExt.hpp>
#include <SRSignal.hpp>
#include <tlhelp32.h>

void init_ImGui_events();
void deinit_ImGui_events();

typedef std::deque<int> KeyCombo;

class SREvents {
	friend LRESULT WINAPI WndProc( HWND hwnd, uint32_t uMsg, WPARAM wParam, LPARAM lParam );
	friend BOOL APIENTRY DllMain( HMODULE hModule, DWORD dwReasonForCall, LPVOID );

	SREvents();
	virtual ~SREvents();

public:
	static SREvents *Instance();
	static void DeleteInstance();

	/**
	 * \brief Проверяет зажата ли клавишами
	 * \param[in] key Код клавиши
	 * \return \b bool -> состояние клавиши (зажата/отпущена)
	 */
	virtual bool isKeyDown( int key );
	/**
	 * \brief Проверяет был ли введен чит-код
	 * \param[in] code код
	 * \return \b bool
	 */
	virtual bool isCode( std::string code );
	/**
	 * \brief Проверяет зажата ли комбинация клавиш
	 * \param[in] combo комбинация клавиш
	 * \return \b bool
	 */
	virtual bool isKeyComboDown( KeyCombo combo );

	/**
	 * \brief Эмуляция нажатия клавиши
	 * \param[in] key Код клавиши
	 * \param[in] time_ms Как долго клавиша будет зажата (в милисекундах)
	 */
	virtual void pressKey( int key, uint32_t time_ms = 20 );

	/**
	 * \brief Добавляет чит-код в обработку
	 * \detail При вводе этого кода будет вызван сигнал eSRKeys::SRKeys_eventCode
	 * \param[in] code Чит-код
	 */
	virtual void addCode( std::string code );
	/**
	 * \brief Добавляет комбинацию клавишь в обработку
	 * \detail При зажатии данной комбинации клавиш будет вызван сигнал eSRKeys::SRKeys_eventCombo
	 * \param combo Комбинация клавиш
	 * \param name Название комбинации
	 */
	virtual void addCombo( KeyCombo combo, std::string name );

	/**
	 * \brief Получить комбинацию клавишь по ее названию
	 * \param name Название комбинации клавиш
	 * \return \b KeyCombo -> комбинация клавиш
	 */
	virtual KeyCombo getCombo( std::string name );

	/**
	 * \brief Удаление чит-код из обработки
	 * \param code Чит-код
	 */
	virtual void deleteCode( std::string code );
	/**
	 * \brief Удаление комбинации клавиш из обработки
	 * \param comboName Название комбинации клавиш
	 */
	virtual void deleteCombo( std::string comboName );

	/**
	 * @brief Прерывает обработку текущего события игрой и другими плагинами
	 * @details Предполагается, что слот вызвавший данный метод, сам вызвал игровой обработчик событий, если
	 * данное событие не надо было "заглушить".
	 */
	virtual void hookEvent();

	/**
	 * @brief Получает состояние игровой клавиши
	 * @details В игре всего 48 клавиш. Известны первые 19 - SRKeys::GameKeys
	 * @details Один и тот же номер клавиши может иметь различные коды состояний, которые определяют значение
	 * данной клавиши
	 * @param id Номер клавиши
	 * @return Состояние клавиши
	 */
	virtual uint16_t gameKeyState( SRKeys::GameKeys id );

	/**
	 * @brief Устанавливает новое состояние игровой клавиши
	 * @details В игре всего 48 клавиш. Известны первые 19 - SRKeys::GameKeys
	 * @details Один и тот же номер клавиши может иметь различные коды состояний, которые определяют значение
	 * данной клавиши
	 * @param id Номер клавиши
	 * @param state Состояние
	 */
	virtual void setGameKeyState( SRKeys::GameKeys id, uint16_t state );

	SRSignal<uint32_t, WPARAM, LPARAM> onEventProc;
	SRSignal<> onScriptLoop;
	SRSignal<> onMainLoop;
	SRSignal<const MODULEENTRY32 &> onInject;
	SRSignal<const MODULEENTRY32 &> onDeinject;

	SRSignal<int> onKeyDown;
	SRSignal<int> onKeyUp;
	SRSignal<int> onKeyPressed;
	SRSignal<std::string> onCode;
	SRSignal<std::string, std::string, std::string> onDebugCode;
	SRSignal<std::string> onCombo;
	SRSignal<> onScrollUp;
	SRSignal<> onScrollDown;
	SRSignal<SRKeys::GameKeys, uint16_t> onGameKeyState;
	SRSignal<SRKeys::GameKeys, uint16_t> onGameKeyStateChanged;

	std::deque<MODULEENTRY32> modules();

protected:
	bool eventHook;
	std::deque<MODULEENTRY32> moduleList;

	bool Event( uint32_t uMsg, WPARAM wParam, LPARAM lParam );
	void Script();
	void Main();
	void Inject();
	void Deinject();

	void processKeyDown( int key );
	void processKeyUp( int key );
	void processCodes();
	void processCombo( std::string comboName );

	void CPad__UpdateHook();

private:
	CCallHook *main;
	CCallHook *script;
	CCallHook *cpad;

	bool needUpdateModuleList;

	std::map<int, bool> keyDown;
	uint8_t code[128]{ 0 };
	uint32_t codeLen = 0;
	uint32_t keys;
	std::map<std::string, std::deque<int>> combos;
	std::deque<std::string> codes;
	std::map<int, std::pair<uint32_t, bool>> emuls;
	uint16_t keyState[0x30]{ 0 };
	uint16_t newKeyState[0x30]{ 0 };

	static SREvents *self;
};

#endif // SRLOOPS_H
