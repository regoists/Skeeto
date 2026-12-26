#pragma once
#include "panels/skeeto_panel_draw.h"

namespace panel_ui {
// Body text and player names stay on the localized game face. Only the title
// and figures change, keeping Latin/CJK fallback independent of the artwork.
struct Faces { const char* title; const char* number; };
inline const Faces& Typeface(PanelTheme theme) {
	static constexpr Faces faces[] = {
		{nullptr, nullptr},
		{"Segoe UI", "Consolas"},
		{"Arial Black", "Arial Black"},
		{"SimSun", "Georgia"}
	};
	static_assert(_countof(faces) == int(PanelTheme::Count));
	return faces[int(theme)];
}
}
