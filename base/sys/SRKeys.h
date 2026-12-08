#ifndef SRKEYBOARD_H
#define SRKEYBOARD_H

#include "SRString.hpp"

namespace SRKeys {
	/**
	 * \brief Возвращает название клавиши по ее номеру
	 * \detail Статичный метод
	 * \param key Код клавиши
	 * \return \b std::string -> Название клавиши
	 */
	std::string getKey( int key );
	/**
	 * \brief Возвращает номер клавиши по ее названию
	 * \detail Статичный метод
	 * \param key Название клавиши
	 * \return \b int -> Код клавиши
	 */
	int getKey( std::string key );

	/**
	 * \brief Создает комбинацию клавиши из строки
	 * \detail Статический метод
	 * \param keys Строка с названиями клавиш, например "VK_CONTROL,VK_MENU,VK_DELETE"
	 * \param sep Символ разделяющий клавиши, например ','
	 * \return \b KeyCombo -> Комбинация клавиш
	 */
	std::deque<int> createCombo( std::string keys, char sep );

	/**
	 * \brief Преобразует KeyCombo в строку
	 * \param combo Комбинация клавиш
	 * \param sep Разделитель клавиш в будующей строке
	 * \return Строка
	 */
	std::string combo2string( std::deque<int> combo, char sep );

	/**
	 * \brief Проверяет валидна ли комбинация клавиш
	 * \param combo Комбинация клавиш
	 * \return валидность
	 */
	bool isComboValid( std::deque<int> combo );

	enum class GameKeysOnFoot : uint8_t {
		Left_or_Right = 0,
		Forward_or_Backward,
		SpecialCtrl_Left_or_Right,
		SpecialCtrl_Up_or_Down,
		Action_or_SecondaryFire,
		PrevWeapon_or_ZoomIn,
		AimWeapon,
		NextWeapon_or_ZoomOut,
		GroupCtrlForward,
		GroupCtrlBack,
		ConversationNO,
		ConversationYES,
		unused,
		ChangeCamera,
		Jump,
		EnterVehicle,
		Sprint,
		Fire,
		Crouch,
		LookBehind
	};
	enum class GameKeysVehicle : uint8_t {
		Left_or_Right = 0,
		Steer_Back_or_Up,
		SpecialCtrl_Left_or_Right,
		SpecialCtrl_Up_or_Down,
		SecondaryFire,
		LookLeft,
		HandBreak,
		LookRight,
		NextRadioStation,
		PreviousRadioStation,
		NO,
		YES_or_TripSkip,
		unused,
		Camera,
		Break_or_Reserve,
		Enter_or_Exit,
		Accelerate,
		Fire,
		Horn,
		Submission
	};
	union GameKeys {
		GameKeys( int keyId );
		GameKeys( GameKeysOnFoot foot );
		GameKeys( GameKeysVehicle veh );
		GameKeysOnFoot onFoot;
		GameKeysVehicle vehicle;
		uint8_t number;
	};
}; // namespace SRKeys

#endif // SRKEYBOARD_H
