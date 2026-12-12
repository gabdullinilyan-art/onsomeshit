#ifndef UI_SNOW_H
#define UI_SNOW_H

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace ui {

/// Одна снежинка. Координаты нормированы к области рисования: x, y в 0..1 (y = 0 сверху).
struct Flake {
	float x, y;
	float size;   // радиус в пикселях при масштабе 1
	float speed;  // высот области в секунду
	float phase;  // фаза покачивания, радианы
	float drift;  // ширин области в секунду
	float spin;   // вращение, радианы
	float spinSpeed;
	float alpha;  // 0.15..0.6
	bool  star;   // рисовать «звёздочкой», а не точкой
};

/// Симуляция снега без привязки к ImGui. Детерминирована для заданного seed.
class SnowField {
public:
	static constexpr size_t kMax = 80;

	explicit SnowField( uint32_t seed = 0x5EEDu ) : _rng( seed ) {}

	void setCount( size_t n ) {
		if ( n > kMax ) n = kMax;
		while ( _flakes.size() > n ) _flakes.pop_back();
		const bool initialFill = _flakes.empty(); // первое заполнение — по всей области, дальше — сверху
		while ( _flakes.size() < n ) _flakes.push_back( spawn( initialFill ) );
	}

	void update( float dt ) {
		if ( !( dt > 0.0f ) ) return;
		if ( dt > 0.1f ) dt = 0.1f;
		for ( auto &f : _flakes ) {
			f.phase += dt * 0.6f;
			if ( f.phase > kTwoPi ) f.phase -= kTwoPi;
			f.spin += f.spinSpeed * dt;
			if ( f.spin > kTwoPi ) f.spin -= kTwoPi;
			f.y += f.speed * dt;
			f.x += ( std::sin( f.phase ) * f.drift ) * dt;
			if ( f.x < -0.05f ) f.x += 1.1f;
			if ( f.x > 1.05f ) f.x -= 1.1f;
			if ( f.y > 1.05f ) f = spawn( false );
		}
	}

	const std::vector<Flake> &flakes() const { return _flakes; }
	size_t count() const { return _flakes.size(); }

private:
	static constexpr float kTwoPi = 6.28318530717959f;

	float rnd( float a, float b ) { return std::uniform_real_distribution<float>( a, b )( _rng ); }

	Flake spawn( bool anywhere ) {
		Flake f;
		f.x			= rnd( 0.0f, 1.0f );
		f.y			= anywhere ? rnd( 0.0f, 1.0f ) : rnd( -0.12f, -0.02f );
		f.star		= rnd( 0.0f, 1.0f ) < 0.25f;
		f.size		= f.star ? rnd( 2.6f, 4.0f ) : rnd( 0.9f, 2.0f );
		f.speed		= rnd( 0.030f, 0.065f ) * ( f.star ? 0.8f : 1.0f ); // ~15..30 px/с при высоте 480
		f.phase		= rnd( 0.0f, kTwoPi );
		f.drift		= rnd( 0.004f, 0.012f );
		f.spin		= rnd( 0.0f, kTwoPi );
		f.spinSpeed = rnd( -0.5f, 0.5f );
		f.alpha		= rnd( 0.15f, 0.60f );
		return f;
	}

	std::mt19937 _rng;
	std::vector<Flake> _flakes;
};

} // namespace ui

#endif // UI_SNOW_H
