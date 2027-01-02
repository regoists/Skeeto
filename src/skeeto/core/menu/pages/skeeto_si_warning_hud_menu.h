#pragma once

enum class SiWarningMenuAction : unsigned char { ToggleSpawn, ToggleProximity, CycleStyle, AdjustSize, ResetPosition };
struct SiWarningMenuItem { SiWarningMenuAction action; };
inline constexpr SiWarningMenuItem kSiWarningMenuItems[] = {
	{SiWarningMenuAction::ToggleSpawn}, {SiWarningMenuAction::ToggleProximity},
	{SiWarningMenuAction::CycleStyle}, {SiWarningMenuAction::AdjustSize},
	{SiWarningMenuAction::ResetPosition},
};

struct MenuPagePaint;
void SiWarningHudMenuPaint(MenuPagePaint& ui);

bool SiWarningHudMenuKey(int digit);
bool SiWarningHudMenuAdjust(int dir);