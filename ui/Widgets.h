#ifndef UI_WIDGETS_H
#define UI_WIDGETS_H

#include <cstdint>
#include <imgui.h>

namespace ui {

struct Fonts {
	ImFont *body  = nullptr; // 17 px
	ImFont *small = nullptr; // 14 px
	ImFont *title = nullptr; // 24 px
	ImFont *large = nullptr; // 30 px
	// Номинальные размеры текста, px при масштабе 1. Рисуем всегда с явным размером,
	// поэтому иерархия сохраняется и со шрифтом по умолчанию (когда системный не нашёлся).
	float bodyPx  = 17.0f;
	float smallPx = 14.0f;
	float titlePx = 24.0f;
	float largePx = 30.0f;
	bool cyrillic = false; // удалось ли загрузить шрифт с кириллицей
};

Fonts &fonts();
/// Масштаб интерфейса (раскладка и размер текста). Меняется только между кадрами.
float &scale();
/// Множитель скорости анимаций виджетов (0.5..2). Вступление он не затрагивает.
float &animSpeed();
/// Строка на русском, если шрифт с кириллицей загружен, иначе английская.
inline const char *L( const char *ru, const char *en ) { return fonts().cyrillic ? ru : en; }

namespace col {
inline ImVec4 white( float a = 1.0f ) { return ImVec4( 1.0f, 1.0f, 1.0f, a ); }
inline ImVec4 gray( float v, float a = 1.0f ) { return ImVec4( v, v, v, a ); }
inline ImVec4 text() { return white( 0.92f ); }
inline ImVec4 textDim() { return white( 0.50f ); }
inline ImVec4 textFaint() { return white( 0.30f ); }
inline ImVec4 border() { return white( 0.09f ); }
} // namespace col

inline ImU32 u32( const ImVec4 &c ) { return ImGui::GetColorU32( c ); }
ImVec4 mix( const ImVec4 &a, const ImVec4 &b, float t );

namespace w {

/// Сглаженное значение, привязанное к виджету (id + номер слота). Само подстраивается под dt и animSpeed().
float State( ImGuiID id, int slot, float target, float speed );
/// Сбросить все состояния (например, при смене масштаба)
void ResetState();

ImVec2 TextSize( ImFont *font, float size, const char *text );
void Text( ImDrawList *dl, ImFont *font, float size, ImVec2 pos, const ImVec4 &color, const char *text );

bool Toggle( const char *label, const char *desc, bool *value );
bool SliderFloat( const char *label, float *value, float lo, float hi, const char *fmt = "%.1f" );
bool SliderInt( const char *label, int *value, int lo, int hi );
bool Button( const char *label, ImVec2 size = ImVec2( 0, 0 ) );
bool Segmented( const char *id, const char *const *items, int count, int *selected );
void Section( const char *text );
/// Строка «название — значение» без взаимодействия
void Info( const char *label, const char *value );

/// Рисует знак-«вспышку». radius в пикселях, grow 0..1 — рост лучей, rotation — радианы.
void DrawMark( ImDrawList *dl, ImVec2 center, float radius, float alpha, float grow, float rotation );

} // namespace w
} // namespace ui

#endif // UI_WIDGETS_H
