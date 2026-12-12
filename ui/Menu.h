#ifndef UI_MENU_H
#define UI_MENU_H

#include <array>
#include <deque>
#include <functional>
#include <string>
#include <vector>

#include <imgui.h>

#include "Snow.h"

namespace ui {

constexpr int kToggleKey = 0x2D; // VK_INSERT

enum SilentBone : int {
	Bone_Head = 0,
	Bone_Neck,
	Bone_Stomach,
	Bone_LeftArm,
	Bone_RightArm,
	Bone_LeftLeg,
	Bone_RightLeg,
	Bone_Count
};

struct SilentAimSettings {
	float fovRadius = 80.0f; // радиус круга FOV вокруг середины противника (px)
	float hitChance = 100.0f; // шанс попадания (0..100%); при 100% без отдачи в круг
	bool drawFov = true; // отрисовка круга FOV на противниках
	std::array<bool, Bone_Count> bones{
		true,  // Head (Голова)
		true,  // Neck (Шея)
		true,  // Stomach (Живот)
		false, // LeftArm (Левая рука)
		false, // RightArm (Правая рука)
		false, // LeftLeg (Левая нога)
		false  // RightLeg (Правая нога)
	};
};

/// Функция, которую модуль регистрирует в меню. Ссылки на Feature стабильны (deque).
struct Feature {
	std::string name;
	std::string description;
	bool enabled = false;
	/// Необязательные настройки. Показываются с анимацией, пока функция включена.
	std::function<void()> drawOptions;
	float measuredH = 0.0f; // служебное: высота блока настроек
};

class Menu {
	Menu();
	~Menu();

public:
	static Menu *Instance();
	static void DeleteInstance();

	/// Шрифты и стиль. Вызывать один раз после ImGui::CreateContext и до первого NewFrame.
	/// fontPath == nullptr: взять Segoe UI из каталога Windows.
	void setup( const char *fontPath = nullptr );

	/// Внутри кадра ImGui (между NewFrame и Render).
	void render();

	/// Показ/скрытие курсора и перехват ввода игры делает владелец (SRCursor). Меню само ничего не патчит.
	void setCursorHandler( std::function<void( bool )> handler ) { _cursorHandler = std::move( handler ); }

	Feature &addFeature( std::string name, std::string description = {}, std::function<void()> options = {} );
	void addTab( std::string name, std::function<void()> draw );

	/// Доступ к состоянию и настройкам встроенной функции Silent Aim
	bool isSilentAimEnabled() const { return _silentAimFeature ? _silentAimFeature->enabled : false; }
	void setSilentAimEnabled( bool v ) {
		if ( _silentAimFeature ) _silentAimFeature->enabled = v;
	}
	SilentAimSettings &silentAimSettings() { return _silentAimSettings; }
	const SilentAimSettings &silentAimSettings() const { return _silentAimSettings; }

	bool isOpen() const { return _open; }
	void setOpen( bool open ) { _open = open; }
	bool introFinished() const { return _introDone; }
	/// Для тестов
	float introTime() const { return _introT; }
	float openProgress() const { return _openT; }
	size_t snowCount() const { return _snow.count(); }
	int currentTab() const { return _tab; }

private:
	struct Tab {
		std::string name;
		std::function<void()> draw;
	};

	static Menu *self;

	void registerDefaultFeatures();
	void drawSilentAimOptions();
	void applyCursor( bool wanted );
	void drawInterface( ImVec2 mn, ImVec2 mx, float contentAlpha, float dt );
	void drawTabContent( int index );
	void drawFeaturesTab();
	void drawSettingsTab();
	void drawSnow( ImDrawList *dl, ImVec2 min, ImVec2 max, float alpha );
	int  tabCount() const { return int( _customTabs.size() ) + 2; }
	const char *tabName( int index ) const;

	bool _ready = false;
	bool _open	= true; // при старте меню открывается вступительной анимацией

	// вступление
	bool _introDone = false;
	float _introT	= 0.0f;

	// открытие/закрытие
	float _openT = 1.0f;

	// положение и перетаскивание
	ImVec2 _pos{ 0, 0 };
	bool _hasPos   = false;
	bool _dragging = false;

	// вкладки и функции
	std::deque<Feature> _features;
	Feature *_silentAimFeature = nullptr;
	SilentAimSettings _silentAimSettings{};
	std::vector<Tab> _customTabs;
	int _tab		= 0;
	float _tabAnim	= 1.0f; // 0..1 — появление содержимого после переключения
	float _hlY		= -1.0f; // анимированная позиция подсветки вкладки
	float _contentY = 0.0f;

	// настройки интерфейса
	bool _snowEnabled = true;
	int _snowCount	  = 28;
	int _snowStyle	  = 2; // 0 точки, 1 звёзды, 2 вперемешку
	float _snowT	  = 1.0f;
	float _scaleWanted = 1.0f;
	float _animWanted  = 1.0f;

	SnowField _snow;

	bool _cursorShown = false;
	std::function<void( bool )> _cursorHandler;
};

} // namespace ui

#endif // UI_MENU_H

