#pragma once
#include "hud/suites/skeeto_hud_suite_ids.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "hud/team/skeeto_team_roster.h"
#include "hud/world/skeeto_survivor_mark_art.h"

namespace interaction_hud {
struct MapPrompt { wchar_t lines[2][64]{}; };
// Suite controls use their own aim-relative position. A standalone style
// uses the existing custom HUD scale and editable position.
bool DrawPersonal(HudSuite style, bool attached, int sw, int sh, float fraction, float seconds,
	const wchar_t* title, const MapPrompt* prompt = nullptr);

// Kept on the stack for one roster traversal. The next frame starts with no
// reserved rectangles, including after idle swaps, disconnects and map changes.
class OverheadBatch {
	HudSuite style;
	int sw, sh, clearance = 0, count = 0;
	survivor_mark_art::Placed placed[kTeamHudMax];
public:
	OverheadBatch(HudSuite theme, int width, int height) : style(theme), sw(width), sh(height) {}
	bool draw(int cx, int cy, WorldHudScale scale, float fraction, float seconds, int noticeLift);
};
}
