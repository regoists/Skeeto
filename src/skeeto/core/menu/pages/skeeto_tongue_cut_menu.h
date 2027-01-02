#pragma once

enum class TongueCutHudMenuAction : unsigned char {
	Toggle, ToggleReady, ToggleResult, ToggleNetComp, SelectAdjOffset, SelectAdjFlash, CycleStyle, SelectAdjScale,
	ResetPosition,
};
struct TongueCutHudMenuItem { TongueCutHudMenuAction action; };
inline constexpr TongueCutHudMenuItem kTongueCutHudMenuItems[] = {
	{TongueCutHudMenuAction::Toggle}, {TongueCutHudMenuAction::ToggleReady}, {TongueCutHudMenuAction::ToggleResult},
	{TongueCutHudMenuAction::ToggleNetComp}, {TongueCutHudMenuAction::SelectAdjOffset},
	{TongueCutHudMenuAction::SelectAdjFlash}, {TongueCutHudMenuAction::CycleStyle},
	{TongueCutHudMenuAction::SelectAdjScale}, {TongueCutHudMenuAction::ResetPosition},
};

bool TongueCutHudMenuKey(int digit);
bool TongueCutHudMenuAdjust(int dir);

struct MenuPagePaint;
void TongueCutHudMenuPaint(MenuPagePaint& ui);
