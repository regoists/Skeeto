#pragma once
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/shared/skeeto_hud_text_fit.h"

namespace survivor {
// Solid HP always starts at the same origin. Amber borrowed health extends
// the lit portion without changing the danger color of the permanent part.
inline void Health(int x, int y, int w, int h, int hp, int total, int cap, COLORREF tint) {
	skfinish::Meter(x, y, w, h, float(hp) / cap, tint);
	if (total <= hp) return;
	const int start = x + (w * hp + cap / 2) / cap;
	const int end = x + (w * total + cap / 2) / cap;
	if (end <= start) return;
	SurfColor(255, 188, 76, 232);
	SurfFill(start, y, end, y + h);
	if (h > 2) {
		SurfColor(255, 245, 181, 214);
		SurfFill(start, y, end, y + 1);
	}
}

inline void Cross(int x, int y, int size, COLORREF ink, int alpha) {
	const int inset = (size + 1) / 3;
	SurfColor(GetRValue(ink), GetGValue(ink), GetBValue(ink), alpha);
	SurfFill(x + inset, y, x + size - inset, y + size);
	SurfFill(x, y + inset, x + inset, y + size - inset);
	SurfFill(x + size - inset, y + inset, x + size, y + size - inset);
}
}
