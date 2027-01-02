#pragma once

enum class TeamHealthMenuAction : unsigned char {
	Toggle, CycleMoveTarget, CycleStyle, AdjustScale, AdjustFont, ResetAllPositions, CycleShow, CycleMaxOthers,
};
struct TeamHealthMenuItem { TeamHealthMenuAction action; };
inline constexpr TeamHealthMenuItem kTeamHealthMenuItems[] = {
	{TeamHealthMenuAction::Toggle},
	{TeamHealthMenuAction::CycleShow},
	{TeamHealthMenuAction::CycleMaxOthers},
	{TeamHealthMenuAction::CycleStyle},
	{TeamHealthMenuAction::AdjustScale},
	{TeamHealthMenuAction::AdjustFont},
	{TeamHealthMenuAction::CycleMoveTarget},
	{TeamHealthMenuAction::ResetAllPositions},
};

bool TeamHudMenuKey(int digit);
bool TeamHudMenuAdjust(int dir);

struct MenuPagePaint;
void TeamHealthMenuPaint(MenuPagePaint& ui);
