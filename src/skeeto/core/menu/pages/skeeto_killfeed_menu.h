#pragma once

enum class KillFeedMenuAction : unsigned char {
	Toggle, AdjustScale, ResetPosition, CycleSiLang, CycleSide, CycleStyle, CycleIconStyle,
};
struct KillFeedMenuItem { KillFeedMenuAction action; };
inline constexpr KillFeedMenuItem kKillFeedMenuItems[] = {
	{KillFeedMenuAction::Toggle},
	{KillFeedMenuAction::CycleSiLang},
	{KillFeedMenuAction::CycleStyle},
	{KillFeedMenuAction::CycleIconStyle},
	{KillFeedMenuAction::CycleSide},
	{KillFeedMenuAction::AdjustScale},
	{KillFeedMenuAction::ResetPosition},
};

struct MenuPagePaint;
void KillFeedMenuPaint(MenuPagePaint& ui);

bool KillFeedHudMenuKey(int digit);
bool KillFeedHudMenuAdjust(int dir);