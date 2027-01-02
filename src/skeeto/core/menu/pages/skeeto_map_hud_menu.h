#pragma once
#include "menu/pages/skeeto_hud_position_menu.h"

inline constexpr PosScaleHudMenuItem kMapProgressHudMenuItems[] = {
	{PosScaleHudMenuAction::Toggle}, {PosScaleHudMenuAction::AdjustScale}, {PosScaleHudMenuAction::ResetPosition},
};

struct MenuPagePaint;
void MapProgressHudMenuPaint(MenuPagePaint& ui);

bool MapProgressHudMenuKey(int digit);
bool MapProgressHudMenuAdjust(int dir);