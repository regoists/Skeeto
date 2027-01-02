#pragma once

#include "ui_main/skeeto_mainui_layout_types.h"

inline constexpr int kMainUiHitMax = kMainUiLayoutMax + 64;
struct MainUiButton { int x0, y0, x1, y1, action; };

// Paint passes a list only when collecting hits. The subsequent input and
// drawing passes share this order until the next registration.
struct MainUiHitList {
	int count = 0;
	MainUiButton rows[kMainUiHitMax];

	void Clear() { count = 0; }
	bool Add(int x0, int y0, int x1, int y1, int action) {
		if (count >= kMainUiHitMax) return false;
		rows[count++] = {x0, y0, x1, y1, action};
		return true;
	}

	// Playback uses double precision for media time. Cvar sliders use float.
	template<class Number>
	bool SliderFraction(int action, int x, Number& fraction) const {
		for (int i = 0; i < count; ++i) {
			const auto& b = rows[i];
			if (b.action != action) continue;
			const int width = b.x1 - b.x0;
			const int pad = width / 24 < 4 ? 4 : width / 24;
			const int span = width - 2 * pad;
			if (span <= 0) return false;
			fraction = Number(x - b.x0 - pad) / span;
			if (fraction < 0) fraction = 0;
			if (fraction > 1) fraction = 1;
			return true;
		}
		return false;
	}
};
