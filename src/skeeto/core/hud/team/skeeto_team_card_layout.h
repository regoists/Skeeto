#pragma once
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/team/skeeto_team_roster.h"
#include <algorithm>

constexpr int kTeamHudSelSelf = kTeamHudCardMax;
constexpr int kTeamHudShowAll = 0;
constexpr int kTeamHudShowSelf = 1;

// Unscaled geometry shared by the reset grid and the seven on-screen styles.
struct TeamCardDesign {
	int width, height, portrait, item, weaponWidth, weaponHeight, bar, padding;
};
inline constexpr TeamCardDesign kTeamCardDesigns[] = {
	{360, 108, 64, 26, 56, 28, 8,  8}, // classic
	{400,  56, 38, 20, 44, 20, 3,  4}, // competitive
	{320,  48, 28, 18, 40, 18, 2,  2}, // minimal
	{340, 104, 56, 24, 52, 26, 0,  8}, // segmented
	{380, 120, 44, 24, 52, 26, 6, 10}, // large numerals
	{360, 104, 56, 24, 52, 26, 7,  8}, // character color
	{360,  90, 48, 22, 48, 24, 6, 10}, // chamfered
};
constexpr int kTeamHudStyleCount = sizeof(kTeamCardDesigns) / sizeof(kTeamCardDesigns[0]);

struct TeamCardLayout {
	const int style;
	const int factor;
	const int width, height;

	TeamCardLayout(int styleId, int scale)
		: style(styleId), factor(scale * g_hudResolutionScalePct),
		  width(Px(kTeamCardDesigns[style].width)), height(Px(kTeamCardDesigns[style].height)) {}

	int Px(int value) const { return (std::max)(1, (value * factor + 5000) / 10000); }
};

struct TeamCardSettings {
	bool enabled = false;
	int font = 22;
	int selected = kTeamHudSelSelf;
	int style = 0;
	int scale = 100;
	int show = kTeamHudShowAll;
	int maxOthers = kTeamHudCardMax;
	int x[kTeamHudCardMax] = {16, 16, 16, 16, 392, 392, 392, 392};
	int y[kTeamHudCardMax] = {16, 124, 232, 340, 16, 124, 232, 340};
	int selfX = 16, selfY = 520;

	TeamCardLayout Layout(bool self = false) const {
		return {style, self ? (std::min)(scale + 20, kHudScaleMax) : scale};
	}
};

extern const TeamCardSettings& g_teamCards;

enum class TeamCardEdit : unsigned char {
	Toggle, CycleMoveTarget, CycleStyle, AdjustScale, AdjustFont, ResetAllPositions, CycleShow, CycleMaxOthers,
};
void TeamCardApplyEdit(TeamCardEdit edit, int direction);
void TeamHudNudgeScreen(int dx, int dy);
const wchar_t* TeamHudPlayerSlotLabel(int slot);
void TeamHudPaintFaceAt(const TeamHudSlot& slot, int anchor, int x, int y, int face, bool empty, const TeamCardLayout& card);
