#pragma once
#include "menu/pages/skeeto_hud_position_menu.h"

inline constexpr PosScaleHudMenuItem kItemHudMenuItems[] = {
	{PosScaleHudMenuAction::Toggle}, {PosScaleHudMenuAction::AdjustScale}, {PosScaleHudMenuAction::ResetPosition},
};

struct MenuPagePaint;
void ItemHudMenuPaint(MenuPagePaint& ui);

bool ItemHudMenuKey(int digit);
bool ItemHudMenuAdjust(int dir);