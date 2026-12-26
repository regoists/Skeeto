#pragma once
#include "hud/suites/common/skeeto_suite_plates.h"

// A pair of independent illustrations. No game reads or Surface work in a style.
namespace hud_suite::progress {
using plates::Ink;
enum class Layer { Ground, Fill, Marker };
enum class Path { Across, Wings, Up, Orbit };

// Across and Wings use horizontal limits and a baseline. Up and Orbit use
// vertical limits and the x of the axis. A ring starts at twelve o'clock.
struct Track { Path path; int start, end, axis; };
struct Layout {
	int w, h;
	Track rail;
	int timeX, timeY, digitHeight; // center and cap height, in design units
	int titleX, titleY;            // no title on overhead markers
	unsigned digits, title;
};

// The renderer supplies an exact tip, advancing with game progress. Animation
// can ornament that tip or a different landmark without delaying the reading.
struct Motion {
	bool compact;
	int x, y;
	float fraction, phase;
};
struct Light { int x, y, alpha; bool mirror = false; };
struct Lights { Light first, second = {}; };
struct Art {
	Layout local, overhead;
	void (*paint)(Ink&,bool compact,Layer);
	Lights (*motion)(const Motion&);
	int periodMs;
};
inline constexpr int markerSize = 32;
inline float pulse(float phase) { return 4.f*phase*(1.f-phase); }
inline void diamond(Ink& p,int x,int y,int w,int h,unsigned rgb,int alpha=255) {
	p.poly(rgb,{{x,y-h},{x+w,y},{x,y+h},{x-w,y}},alpha);
}
} // namespace hud_suite::progress

#define SKEETO_HUD_SUITE(id, stem) namespace hud_suite::stem##_suite { const progress::Art& Interaction(); }
#include "hud/suites/skeeto_hud_suite_list.inl"
#undef SKEETO_HUD_SUITE
