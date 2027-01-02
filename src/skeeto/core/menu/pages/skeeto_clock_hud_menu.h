#pragma once

enum class ClockHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition, ToggleTexture };
struct ClockHudMenuItem { ClockHudMenuAction action; };
inline constexpr ClockHudMenuItem kClockHudMenuItems[] = {
	{ClockHudMenuAction::Toggle},
	{ClockHudMenuAction::ToggleTexture},
	{ClockHudMenuAction::AdjustScale},
	{ClockHudMenuAction::ResetPosition},
};

struct MenuPagePaint;
void ClockHudMenuPaint(MenuPagePaint& ui);
bool ClockHudMenuKey(int digit);
bool ClockHudMenuAdjust(int dir);
