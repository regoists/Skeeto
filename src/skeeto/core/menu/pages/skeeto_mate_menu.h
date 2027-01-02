#pragma once

enum class MateAlertMenuAction : unsigned char { Toggle, ToggleTexture, AdjustScale, ResetPosition };
struct MateAlertMenuItem { MateAlertMenuAction action; };
inline constexpr MateAlertMenuItem kMateAlertMenuItems[] = {
	{MateAlertMenuAction::Toggle}, {MateAlertMenuAction::ToggleTexture}, {MateAlertMenuAction::AdjustScale}, {MateAlertMenuAction::ResetPosition},
};

struct MenuPagePaint;
void MateAlertHudMenuPaint(MenuPagePaint& ui);

bool MateAlertHudMenuKey(int digit);
bool MateAlertHudMenuAdjust(int dir);