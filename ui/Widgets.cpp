#include "Widgets.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <unordered_map>

#include <imgui_internal.h>

#include "Anim.h"

namespace ui {

Fonts &fonts() {
	static Fonts f;
	return f;
}
float &scale() {
	static float s = 1.0f;
	return s;
}
float &animSpeed() {
	static float s = 1.0f;
	return s;
}

ImVec4 mix( const ImVec4 &a, const ImVec4 &b, float t ) {
	return ImVec4( anim::lerp( a.x, b.x, t ), anim::lerp( a.y, b.y, t ), anim::lerp( a.z, b.z, t ),
				   anim::lerp( a.w, b.w, t ) );
}

namespace w {

static std::unordered_map<uint64_t, float> g_state;

float State( ImGuiID id, int slot, float target, float speed ) {
	if ( g_state.size() > 4096 ) g_state.clear(); // защита от бесконечного роста
	const uint64_t key = ( uint64_t( id ) << 8 ) | uint64_t( slot & 0xFF );
	auto it = g_state.find( key );
	if ( it == g_state.end() ) it = g_state.emplace( key, target ).first; // первый кадр: без «пролёта» из нуля
	const float dt = anim::sanitizeDt( ImGui::GetIO().DeltaTime );
	it->second	   = anim::approach( it->second, target, speed * animSpeed(), dt );
	if ( std::fabs( it->second - target ) < 0.0005f ) it->second = target;
	return it->second;
}

void ResetState() { g_state.clear(); }

ImVec2 TextSize( ImFont *font, float size, const char *text ) {
	if ( !font || !text ) return ImVec2( 0, 0 );
	return font->CalcTextSizeA( size, FLT_MAX, 0.0f, text );
}

void Text( ImDrawList *dl, ImFont *font, float size, ImVec2 pos, const ImVec4 &color, const char *text ) {
	if ( !dl || !font || !text ) return;
	dl->AddText( font, size, pos, u32( color ), text );
}


bool Toggle( const char *label, const char *desc, bool *value ) {
	ImGuiWindow *win = ImGui::GetCurrentWindow();
	if ( win->SkipItems || !value ) return false;
	const float S	 = scale();
	const ImGuiID id = win->GetID( label );
	const float W	 = ImGui::GetContentRegionAvailWidth();
	const float H	 = ( desc ? 62.0f : 48.0f ) * S;
	const ImVec2 p	 = win->DC.CursorPos;
	const ImRect bb( p, ImVec2( p.x + W, p.y + H ) );
	ImGui::ItemSize( bb );
	if ( !ImGui::ItemAdd( bb, id ) ) return false;

	bool hovered = false, held = false;
	const bool pressed = ImGui::ButtonBehavior( bb, id, &hovered, &held );
	if ( pressed ) *value = !*value;

	const float on	= State( id, 0, *value ? 1.0f : 0.0f, 14.0f );
	const float hov = State( id, 1, hovered ? 1.0f : 0.0f, 14.0f );
	const float prs = State( id, 2, held ? 1.0f : 0.0f, 24.0f );

	ImDrawList *dl = win->DrawList;
	dl->AddRectFilled( bb.Min, bb.Max, u32( col::white( 0.025f + 0.04f * hov ) ), 10.0f * S );

	const float bodyPx = ( fonts().bodyPx * scale() ), smallPx = ( fonts().smallPx * scale() );
	const float ly	   = desc ? bb.Min.y + 11.0f * S : bb.Min.y + ( H - bodyPx ) * 0.5f;
	Text( dl, fonts().body, bodyPx, ImVec2( bb.Min.x + 16.0f * S, ly ), mix( col::white( 0.78f ), col::text(), on ), label );
	if ( desc )
		Text( dl, fonts().small, smallPx, ImVec2( bb.Min.x + 16.0f * S, ly + bodyPx + 4.0f * S ), col::textDim(), desc );

	// переключатель-«таблетка»
	const float tw = 42.0f * S, th = 24.0f * S;
	const ImVec2 t0( bb.Max.x - 16.0f * S - tw, bb.Min.y + ( H - th ) * 0.5f );
	const ImVec2 t1( t0.x + tw, t0.y + th );
	dl->AddRectFilled( t0, t1, u32( mix( col::white( 0.12f ), col::white( 0.94f ), on ) ), th * 0.5f );
	dl->AddRect( t0, t1, u32( col::white( 0.10f * ( 1.0f - on ) ) ), th * 0.5f );

	const float stretch = 1.0f + 0.30f * ( 4.0f * on * ( 1.0f - on ) ) + 0.18f * prs; // «резиновая» ручка при движении
	const float kh		= 16.0f * S, kw = kh * stretch;
	const float travel	= tw - 4.0f * S * 2.0f - kw;
	const float kx		= t0.x + 4.0f * S + travel * anim::easeInOutCubic( on );
	const ImVec2 k0( kx, t0.y + ( th - kh ) * 0.5f );
	dl->AddRectFilled( k0, ImVec2( k0.x + kw, k0.y + kh ), u32( mix( col::white( 0.80f ), col::gray( 0.04f ), on ) ), kh * 0.5f );
	return pressed;
}

static bool SliderCore( const char *label, double *v, double lo, double hi, bool isInt, const char *fmt ) {
	ImGuiWindow *win = ImGui::GetCurrentWindow();
	if ( win->SkipItems || !v || !( hi > lo ) ) return false;
	const float S	 = scale();
	const ImGuiID id = win->GetID( label );
	const float W	 = ImGui::GetContentRegionAvailWidth();
	const float H	 = 58.0f * S;
	const ImVec2 p	 = win->DC.CursorPos;
	const ImRect bb( p, ImVec2( p.x + W, p.y + H ) );
	ImGui::ItemSize( bb );
	if ( !ImGui::ItemAdd( bb, id ) ) return false;

	if ( !std::isfinite( *v ) ) *v = lo;
	*v = std::min( std::max( *v, lo ), hi );

	const float pad	 = 16.0f * S;
	const float trkL = bb.Min.x + pad, trkR = bb.Max.x - pad, trkY = bb.Min.y + 43.0f * S;
	const ImRect hit( ImVec2( bb.Min.x, bb.Min.y + 26.0f * S ), bb.Max );

	bool hovered = false, held = false;
	ImGui::ButtonBehavior( hit, id, &hovered, &held );

	bool changed = false;
	if ( held && trkR > trkL ) {
		const float r = anim::clamp01( ( ImGui::GetIO().MousePos.x - trkL ) / ( trkR - trkL ) );
		double nv	  = lo + double( r ) * ( hi - lo );
		if ( isInt ) nv = std::round( nv );
		if ( nv != *v ) {
			*v		= nv;
			changed = true;
		}
	}

	const float ratio = float( ( *v - lo ) / ( hi - lo ) );
	const float fill  = State( id, 0, ratio, 22.0f );
	const float hov	  = State( id, 1, ( hovered || held ) ? 1.0f : 0.0f, 16.0f );
	const float bg	  = State( id, 2, hovered ? 1.0f : 0.0f, 14.0f );

	ImDrawList *dl = win->DrawList;
	dl->AddRectFilled( bb.Min, bb.Max, u32( col::white( 0.025f + 0.04f * bg ) ), 10.0f * S );

	const float bodyPx = ( fonts().bodyPx * scale() );
	Text( dl, fonts().body, bodyPx, ImVec2( bb.Min.x + pad, bb.Min.y + 10.0f * S ), col::text(), label );

	char buf[48];
	if ( isInt )
		std::snprintf( buf, sizeof( buf ), "%d", int( *v ) );
	else
		std::snprintf( buf, sizeof( buf ), fmt ? fmt : "%.1f", *v );
	const ImVec2 vs = TextSize( fonts().body, bodyPx, buf );
	Text( dl, fonts().body, bodyPx, ImVec2( bb.Max.x - pad - vs.x, bb.Min.y + 10.0f * S ), col::textDim(), buf );

	const float th = 4.0f * S;
	dl->AddRectFilled( ImVec2( trkL, trkY - th * 0.5f ), ImVec2( trkR, trkY + th * 0.5f ), u32( col::white( 0.12f ) ), th );
	const float fx = anim::lerp( trkL, trkR, anim::clamp01( fill ) );
	if ( fx > trkL + 0.5f )
		dl->AddRectFilled( ImVec2( trkL, trkY - th * 0.5f ), ImVec2( fx, trkY + th * 0.5f ), u32( col::white( 0.92f ) ), th );
	const float kr = ( 5.5f + 2.0f * hov ) * S;
	dl->AddCircleFilled( ImVec2( fx, trkY ), kr + 3.0f * S * hov, u32( col::white( 0.10f * hov ) ), 24 );
	dl->AddCircleFilled( ImVec2( fx, trkY ), kr, u32( col::white( 1.0f ) ), 24 );
	return changed;
}

bool SliderFloat( const char *label, float *value, float lo, float hi, const char *fmt ) {
	if ( !value ) return false;
	double d	= *value;
	const bool c = SliderCore( label, &d, lo, hi, false, fmt );
	if ( c ) *value = float( d );
	else if ( !std::isfinite( *value ) || *value < lo || *value > hi ) *value = float( d ); // нормализация
	return c;
}

bool SliderInt( const char *label, int *value, int lo, int hi ) {
	if ( !value ) return false;
	double d	 = *value;
	const bool c = SliderCore( label, &d, lo, hi, true, nullptr );
	*value		 = int( d ); // SliderCore уже зажала значение в диапазон
	return c;
}

bool Button( const char *label, ImVec2 size ) {
	ImGuiWindow *win = ImGui::GetCurrentWindow();
	if ( win->SkipItems ) return false;
	const float S	 = scale();
	const ImGuiID id = win->GetID( label );
	const float bodyPx = ( fonts().bodyPx * scale() );
	const ImVec2 ts	   = TextSize( fonts().body, bodyPx, label );
	if ( size.x <= 0.0f ) size.x = ts.x + 36.0f * S;
	if ( size.y <= 0.0f ) size.y = 38.0f * S;
	const ImVec2 p = win->DC.CursorPos;
	const ImRect bb( p, ImVec2( p.x + size.x, p.y + size.y ) );
	ImGui::ItemSize( bb );
	if ( !ImGui::ItemAdd( bb, id ) ) return false;

	bool hovered = false, held = false;
	const bool pressed = ImGui::ButtonBehavior( bb, id, &hovered, &held );
	const float hov	   = State( id, 0, hovered ? 1.0f : 0.0f, 16.0f );
	const float prs	   = State( id, 1, held ? 1.0f : 0.0f, 28.0f );

	ImDrawList *dl = win->DrawList;
	const float inset = 1.5f * S * prs;
	const ImVec2 a( bb.Min.x + inset, bb.Min.y + inset ), b( bb.Max.x - inset, bb.Max.y - inset );
	dl->AddRectFilled( a, b, u32( mix( col::white( 0.04f ), col::white( 0.92f ), hov ) ), 10.0f * S );
	dl->AddRect( a, b, u32( col::white( 0.16f * ( 1.0f - hov ) ) ), 10.0f * S );
	Text( dl, fonts().body, bodyPx, ImVec2( bb.Min.x + ( size.x - ts.x ) * 0.5f, bb.Min.y + ( size.y - bodyPx ) * 0.5f ),
		  mix( col::text(), col::gray( 0.04f ), hov ), label );
	return pressed;
}

bool Segmented( const char *idStr, const char *const *items, int count, int *selected ) {
	ImGuiWindow *win = ImGui::GetCurrentWindow();
	if ( win->SkipItems || !items || count < 1 || !selected ) return false;
	*selected = std::min( std::max( *selected, 0 ), count - 1 );

	const float S	 = scale();
	const ImGuiID id = win->GetID( idStr );
	const float W	 = ImGui::GetContentRegionAvailWidth();
	const float H	 = 40.0f * S;
	const ImVec2 p	 = win->DC.CursorPos;
	const ImRect bb( p, ImVec2( p.x + W, p.y + H ) );
	ImGui::ItemSize( bb );
	if ( !ImGui::ItemAdd( bb, id ) ) return false;

	ImDrawList *dl = win->DrawList;
	dl->AddRectFilled( bb.Min, bb.Max, u32( col::white( 0.05f ) ), 10.0f * S );

	const float inset = 3.0f * S;
	const float segW  = ( W - inset * 2.0f ) / float( count );
	const float pos	  = State( id, 0, float( *selected ), 16.0f );
	const float ix	  = bb.Min.x + inset + segW * pos;
	dl->AddRectFilled( ImVec2( ix, bb.Min.y + inset ), ImVec2( ix + segW, bb.Max.y - inset ), u32( col::white( 0.94f ) ), 8.0f * S );

	bool changed	   = false;
	const float bodyPx = ( fonts().bodyPx * scale() );
	for ( int i = 0; i < count; ++i ) {
		const ImRect seg( ImVec2( bb.Min.x + inset + segW * i, bb.Min.y ), ImVec2( bb.Min.x + inset + segW * ( i + 1 ), bb.Max.y ) );
		ImGui::PushID( i );
		const ImGuiID sid = win->GetID( "seg" );
		ImGui::PopID();
		bool hv = false, hd = false;
		if ( ImGui::ButtonBehavior( seg, sid, &hv, &hd ) && *selected != i ) {
			*selected = i;
			changed	  = true;
		}
		const float near = 1.0f - anim::clamp01( std::fabs( pos - float( i ) ) ); // 1 когда индикатор под пунктом
		const ImVec2 ts	 = TextSize( fonts().body, bodyPx, items[i] );
		Text( dl, fonts().body, bodyPx, ImVec2( seg.Min.x + ( segW - ts.x ) * 0.5f, bb.Min.y + ( H - bodyPx ) * 0.5f ),
			  mix( hv ? col::white( 0.85f ) : col::textDim(), col::gray( 0.04f ), near ), items[i] );
	}
	return changed;
}

void Section( const char *text ) {
	ImGuiWindow *win = ImGui::GetCurrentWindow();
	if ( win->SkipItems ) return;
	const float S = scale();
	const float W = ImGui::GetContentRegionAvailWidth();
	const ImVec2 p = win->DC.CursorPos;
	const float H  = 34.0f * S;
	ImGui::ItemSize( ImVec2( W, H ) );
	Text( win->DrawList, fonts().small, ( fonts().smallPx * scale() ), ImVec2( p.x + 4.0f * S, p.y + H - ( fonts().smallPx * scale() ) - 6.0f * S ),
		  col::textFaint(), text );
}

void Info( const char *label, const char *value ) {
	ImGuiWindow *win = ImGui::GetCurrentWindow();
	if ( win->SkipItems ) return;
	const float S = scale();
	const float W = ImGui::GetContentRegionAvailWidth();
	const ImVec2 p = win->DC.CursorPos;
	const float H  = 36.0f * S;
	ImGui::ItemSize( ImVec2( W, H ) );
	const float bodyPx = ( fonts().bodyPx * scale() );
	win->DrawList->AddRectFilled( p, ImVec2( p.x + W, p.y + H ), u32( col::white( 0.025f ) ), 10.0f * S );
	Text( win->DrawList, fonts().body, bodyPx, ImVec2( p.x + 16.0f * S, p.y + ( H - bodyPx ) * 0.5f ), col::textDim(), label );
	const ImVec2 vs = TextSize( fonts().body, bodyPx, value );
	Text( win->DrawList, fonts().body, bodyPx, ImVec2( p.x + W - 16.0f * S - vs.x, p.y + ( H - bodyPx ) * 0.5f ), col::text(), value );
}

void DrawMark( ImDrawList *dl, ImVec2 c, float r, float alpha, float grow, float rotation ) {
	if ( !dl || !( r > 0.0f ) || !( alpha > 0.0f ) ) return;
	static const float kLen[12] = { 1.00f, 0.74f, 0.92f, 0.68f, 0.98f, 0.78f, 0.94f, 0.70f, 1.00f, 0.76f, 0.90f, 0.72f };
	const float thick = std::max( 1.5f, r * 0.17f );
	for ( int i = 0; i < 12; ++i ) {
		// каждый луч начинает расти чуть позже предыдущего
		const float g = anim::easeOutCubic( anim::clamp01( grow * 1.7f - float( i ) * 0.07f ) );
		if ( g <= 0.0f ) continue;
		const float a  = rotation + float( i ) * ( anim::kPi * 2.0f / 12.0f );
		const float cs = std::cos( a ), sn = std::sin( a );
		const float r0 = r * 0.16f, r1 = r0 + ( r * kLen[i] - r0 ) * g;
		const ImVec2 p0( c.x + cs * r0, c.y + sn * r0 ), p1( c.x + cs * r1, c.y + sn * r1 );
		const ImU32 colU = ImGui::GetColorU32( ImVec4( 1, 1, 1, alpha ) );
		dl->AddLine( p0, p1, colU, thick );
		dl->AddCircleFilled( p1, thick * 0.5f, colU, 10 );
		dl->AddCircleFilled( p0, thick * 0.5f, colU, 10 );
	}
}

} // namespace w
} // namespace ui
