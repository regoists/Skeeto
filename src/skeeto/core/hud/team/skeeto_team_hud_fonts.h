#pragma once
#include "hud/shared/skeeto_hud_layout.h"

#include <algorithm>

extern int g_teamHudFont;

// Small labels also appear on standalone equipment icons. Round the team size
// before the 5/6 reduction so labels and teammate cards keep the same raster.
inline int TeamHudFontPx() {
	const int base = std::clamp(g_teamHudFont, kHudFontMin, kHudFontMax);
	return (std::max)(1, (base * g_hudResolutionScalePct + 50) / 100);
}

inline int TeamHudSmallFontPx(int teamPx) {
	return (std::max)(14, teamPx * 5 / 6);
}

// Capture portraits also draw the name fallback and incapacitation badge.
void TeamHudEnsurePortraitFont();
