#pragma once

#include "hud/team/skeeto_team_card_layout.h"

struct TeamHealthMenuItem { TeamCardEdit action; };
inline constexpr TeamHealthMenuItem kTeamHealthMenuItems[] = {
	{TeamCardEdit::Toggle},
	{TeamCardEdit::CycleShow},
	{TeamCardEdit::CycleMaxOthers},
	{TeamCardEdit::CycleStyle},
	{TeamCardEdit::AdjustScale},
	{TeamCardEdit::AdjustFont},
	{TeamCardEdit::CycleMoveTarget},
	{TeamCardEdit::ResetAllPositions},
};

bool TeamHudMenuKey(int digit);
bool TeamHudMenuAdjust(int dir);

struct MenuPagePaint;
void TeamHealthMenuPaint(MenuPagePaint& ui);
