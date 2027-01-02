#pragma once

#include "hud/satellite/skeeto_clock_hud.h"

struct ClockHudMenuItem { ClockHudEdit action; };
inline constexpr ClockHudMenuItem kClockHudMenuItems[] = {
	{ClockHudEdit::Toggle},
	{ClockHudEdit::ToggleTexture},
	{ClockHudEdit::AdjustScale},
	{ClockHudEdit::ResetPosition},
};

struct MenuPagePaint;
void ClockHudMenuPaint(MenuPagePaint& ui);
bool ClockHudMenuKey(int digit);
bool ClockHudMenuAdjust(int dir);
