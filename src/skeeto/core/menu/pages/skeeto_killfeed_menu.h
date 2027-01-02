#pragma once

#include "killfeed/skeeto_killfeed_settings.h"

struct KillFeedMenuItem { KillFeedEdit action; };
inline constexpr KillFeedMenuItem kKillFeedMenuItems[] = {
	{KillFeedEdit::Toggle},
	{KillFeedEdit::CycleSiLang},
	{KillFeedEdit::CycleStyle},
	{KillFeedEdit::CycleIconStyle},
	{KillFeedEdit::CycleSide},
	{KillFeedEdit::AdjustScale},
	{KillFeedEdit::ResetPosition},
};

struct MenuPagePaint;
void KillFeedMenuPaint(MenuPagePaint& ui);

bool KillFeedHudMenuKey(int digit);
bool KillFeedHudMenuAdjust(int dir);