#pragma once
// Bake-time GDI+ and pixel helpers shared by the suite art units.
#include "hud/suites/common/skeeto_suite_atlas.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace hud_suite {
void Fit(Gdiplus::Graphics& g, Region r, int w, int h);
// Rows are largest first so a single supersampling buffer serves every size.
struct DigitRow { const Region* glyphs; int height; };
bool BakeDigits(const SuiteArt& art, BYTE* data, int width, const DigitRow* sizes, int count);
bool Figures(Gdiplus::Graphics& target, BYTE* data, const Atlas& a);
void Symbols(Gdiplus::Graphics& g, const Atlas& a);
bool Legends(Gdiplus::Graphics& g, const Atlas& a);
void Path(const GlyphPainter& p, std::initializer_list<Gdiplus::Point> points, bool cut = false);
// The shared head in profile used by the feed marks.
void Profile(const GlyphPainter& p, bool reverse);

// Distance across a single pixel approximates area coverage at each sloped
// edge. Keep a constant rake and stroke across all five inventory slots.
inline float coverage(float d) { return std::clamp(d+.5f,0.f,1.f); }
// Baked marks only use small, finite coordinates. Accumulate their squares
// in double to preserve the rounding of subpixel keylines without hypot's
// overflow handling on every sample.
inline float MarkRadius(float x,float y) {
	return float(std::sqrt(double(x)*x+double(y)*y));
}
// Truncated remainder for atlas units, including negative rail offsets.
// The short repeat counts and single-precision periods multiply exactly here.
inline float MarkPhase(float x,float period) {
	const int turns=int(double(x)/period);
	return float(x-turns*double(period));
}
// Dry brush grain shared by the print and ink-wash masks.
float BrushCoverage(int x, int y, float u, float v);
// Weapon-gauge pointer: white silhouette inside a dark keyline.
inline unsigned KeylineShade(float d) { return d<=0 ? 0xffffffu : d<1.65f ? 0x101821u : 0u; }

struct MaskTexel {
	int x, y;
	float px, py, u, v, along, side, edge;
};
// Raked rail/plate mask: shape() refines the side coverage of each texel.
template<class Shape>
void MaskPixels(BYTE* data, const Atlas& a, Region r, float skew, Shape shape) {
	for (int y=0; y<r.h; ++y) {
		const float py = y+.5f, v = py/r.h;
		BYTE* p = data + 4*((r.y+y)*a.width+r.x);
		for (int x=0; x<r.w; ++x, p+=4) {
			const float px = x+.5f, u = px/r.w;
			const float along = px+skew*py;
			const float d = (std::min)(along-skew*r.h,r.w-along);
			const float side = coverage(d);
			const float edge = (std::min)(d,(std::min)(py,r.h-py));
			float alpha = side, luma = 255;
			shape(MaskTexel{x,y,px,py,u,v,along,side,edge},alpha,luma);
			p[0] = p[1] = p[2] = BYTE(luma);
			p[3] = BYTE(255*alpha+.5f);
		}
	}
}

void Finishes(BYTE* data, const Atlas& a, float scale);
void AmmoArt(BYTE* data, const Atlas& a);
// Resolve small multicolor silhouettes in straight RGBA, including the dark keyline.
void ColorMark(BYTE* data, const Atlas& a, int mark, unsigned (*sample)(float x, float y));
}
