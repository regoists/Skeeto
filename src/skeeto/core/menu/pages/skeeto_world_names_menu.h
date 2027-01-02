#pragma once

enum class WorldNamesMenuAction : unsigned char { ToggleVisible, CycleColor, AdjustSize, ResetStyle };
struct WorldNamesMenuItem { WorldNamesMenuAction action; };
inline constexpr WorldNamesMenuItem kWorldNamesMenuItems[] = {
	{WorldNamesMenuAction::ToggleVisible}, {WorldNamesMenuAction::CycleColor},
	{WorldNamesMenuAction::AdjustSize}, {WorldNamesMenuAction::ResetStyle},
};

struct MenuPagePaint;
void WorldNamesMenuPaint(MenuPagePaint& ui);

bool WorldNamesMenuKey(int digit);
bool WorldNamesMenuAdjust(int dir);
