#pragma once
#include "hud/team/skeeto_team_card_layout.h"

#include <algorithm>

// Small labels also appear on standalone equipment icons. Round the team size
// before the 5/6 reduction so labels and teammate cards keep the same raster.
inline int TeamHudFontPx() {
	return (std::max)(1, (g_teamCards.font * g_hudResolutionScalePct + 50) / 100);
}

inline int TeamHudSmallFontPx(int teamPx) {
	return (std::max)(14, teamPx * 5 / 6);
}

// Capture portraits also draw the name fallback and incapacitation badge.
void TeamHudEnsurePortraitFont();
