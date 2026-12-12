#ifndef UI_ANIM_H
#define UI_ANIM_H

#include <cmath>

// Чистая математика анимаций: без ImGui и без игры, проверяется отдельно (tests/ui_logic_test.cpp).
namespace ui::anim {

constexpr float kPi = 3.14159265358979f;

inline float clamp01( float v ) {
	if ( !( v > 0.0f ) ) return 0.0f; // NaN -> 0
	return v > 1.0f ? 1.0f : v;
}

inline float lerp( float a, float b, float t ) { return a + ( b - a ) * t; }

/// Прогресс t внутри отрезка [a, b], результат 0..1
inline float segment( float t, float a, float b ) {
	if ( b <= a ) return t >= b ? 1.0f : 0.0f;
	return clamp01( ( t - a ) / ( b - a ) );
}

inline float easeOutCubic( float t ) {
	t = clamp01( t );
	const float u = 1.0f - t;
	return 1.0f - u * u * u;
}
inline float easeInCubic( float t ) {
	t = clamp01( t );
	return t * t * t;
}
inline float easeInOutCubic( float t ) {
	t = clamp01( t );
	if ( t < 0.5f ) return 4.0f * t * t * t;
	const float u = -2.0f * t + 2.0f;
	return 1.0f - u * u * u / 2.0f;
}
inline float easeOutBack( float t ) {
	t = clamp01( t );
	const float c1 = 1.70158f, c3 = c1 + 1.0f;
	const float u = t - 1.0f;
	return 1.0f + c3 * u * u * u + c1 * u * u;
}
inline float smoothstep( float t ) {
	t = clamp01( t );
	return t * t * ( 3.0f - 2.0f * t );
}

/// Защита от скачков времени (сворачивание игры, загрузка, пауза): 0..0.1 c
inline float sanitizeDt( float dt ) {
	if ( !( dt > 0.0f ) ) return 0.0f;
	return dt > 0.1f ? 0.1f : dt;
}

/// Экспоненциальное сглаживание, не зависит от частоты кадров
inline float approach( float cur, float target, float speed, float dt ) {
	if ( !std::isfinite( cur ) ) return target;
	const float k = 1.0f - std::exp( -speed * dt );
	return cur + ( target - cur ) * k;
}

/// Тайминги вступительной анимации, секунды
struct IntroTimes {
	float appear	= 0.60f; // иконка раскрывается
	float hold		= 0.70f; // иконка живёт одна
	float expand	= 1.00f; // иконка -> полное меню
	float welcome	= 2.40f; // приветствие
	float settle	= 0.75f; // иконка уезжает в шапку, появляется интерфейс

	float expandStart() const { return appear + hold; }
	float expandEnd() const { return expandStart() + expand; }
	float settleStart() const { return expandEnd() + welcome; }
	float end() const { return settleStart() + settle; }
};

struct IntroFrame {
	float iconAlpha;  // 0..1
	float iconScale;  // 0.55..1 (с перелётом)
	float bloom;      // 0..1 рост лучей
	float ring;       // 0..1 кольцо-пульс (0 = нет)
	float expand;     // 0..1 размер панели
	float welcome;    // 0..1 прозрачность приветствия
	float settle;     // 0..1 иконка -> шапка
	float content;    // 0..1 прозрачность интерфейса
	bool  done;
};

inline IntroFrame introAt( float t, const IntroTimes &k = IntroTimes() ) {
	IntroFrame f{};
	if ( !( t > 0.0f ) ) t = 0.0f;
	const float appear = segment( t, 0.0f, k.appear );
	f.iconAlpha = clamp01( t / 0.35f );
	f.iconScale = lerp( 0.55f, 1.0f, easeOutBack( appear ) );
	f.bloom		= easeOutCubic( appear );
	f.ring		= segment( t, k.appear, k.expandStart() );
	f.expand	= easeInOutCubic( segment( t, k.expandStart(), k.expandEnd() ) );
	const float in	= easeOutCubic( segment( t, k.expandEnd() - 0.10f, k.expandEnd() + 0.50f ) );
	const float out = easeInCubic( segment( t, k.settleStart(), k.settleStart() + 0.35f ) );
	f.welcome		= in * ( 1.0f - out );
	f.settle		= easeInOutCubic( segment( t, k.settleStart(), k.end() ) );
	f.content		= easeOutCubic( segment( t, k.settleStart() + 0.30f, k.end() ) );
	f.done			= t >= k.end();
	return f;
}

} // namespace ui::anim

#endif // UI_ANIM_H
