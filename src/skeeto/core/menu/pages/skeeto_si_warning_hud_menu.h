#pragma once

#include "clientux/listen/skeeto_silent_si.h"

struct SiWarningMenuItem { SiWarningHudEdit action; };
inline constexpr SiWarningMenuItem kSiWarningMenuItems[] = {
	{SiWarningHudEdit::ToggleSpawn}, {SiWarningHudEdit::ToggleProximity},
	{SiWarningHudEdit::CycleStyle}, {SiWarningHudEdit::AdjustSize},
	{SiWarningHudEdit::ResetPosition},
};

struct MenuPagePaint;
void SiWarningHudMenuPaint(MenuPagePaint& ui);

bool SiWarningHudMenuKey(int digit);
bool SiWarningHudMenuAdjust(int dir);