#pragma once

enum class CfgOverrideMenuAction : unsigned char {
	ToggleEnabled, CyclePreset, RescanPresets, ApplyNow, ToggleRestore,
};
struct CfgOverrideMenuItem { CfgOverrideMenuAction action; };
static constexpr CfgOverrideMenuItem kCfgOverrideMenuItems[] = {
	{CfgOverrideMenuAction::ToggleEnabled}, {CfgOverrideMenuAction::CyclePreset},
	{CfgOverrideMenuAction::RescanPresets}, {CfgOverrideMenuAction::ApplyNow},
	{CfgOverrideMenuAction::ToggleRestore},
};

bool CfgOverrideMenuKey(int digit);
bool CfgOverrideMenuAdjust(int dir);

struct MenuPagePaint;
void CfgOverrideMenuPaint(MenuPagePaint& ui);
