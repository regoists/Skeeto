#pragma once

#include <cstddef>

#include "settings/skeeto_overlay_hud_settings.h"
#include "shared/skeeto_ui_text.h"
enum class OverlayHudEditAction : unsigned char {
	ToggleReloadHideXhair,
	ToggleEnabled,
	AdjustSize,
	Reset,
	CycleColor,
	ToggleAmmoText,
	CycleAmmoSide,
	CycleFireSide,
	ToggleFireReload,
	ToggleFireRecovery,
};
struct OverlayHudEditMenuItem { OverlayHudEditAction action; };
inline constexpr OverlayHudEditMenuItem kOverlayAmmoEditItems[] = {
	{OverlayHudEditAction::ToggleEnabled},
	{OverlayHudEditAction::ToggleAmmoText},
	{OverlayHudEditAction::CycleAmmoSide},
	{OverlayHudEditAction::CycleColor},
	{OverlayHudEditAction::AdjustSize},
	{OverlayHudEditAction::Reset},
};
inline constexpr OverlayHudEditMenuItem kOverlayReloadEditItems[] = {
	{OverlayHudEditAction::ToggleEnabled},
	{OverlayHudEditAction::ToggleReloadHideXhair},
	{OverlayHudEditAction::CycleColor},
	{OverlayHudEditAction::AdjustSize},
	{OverlayHudEditAction::Reset},
};
inline constexpr OverlayHudEditMenuItem kOverlayFireEditItems[] = {
	{OverlayHudEditAction::ToggleEnabled},
	{OverlayHudEditAction::ToggleFireReload},
	{OverlayHudEditAction::ToggleFireRecovery},
	{OverlayHudEditAction::CycleFireSide},
	{OverlayHudEditAction::AdjustSize},
	{OverlayHudEditAction::Reset},
};
template <size_t N>
inline constexpr int OverlayHudEditItemCount(const OverlayHudEditMenuItem (&items)[N]) {
	return static_cast<int>(N);
}
enum class OverlayHudRootAction : unsigned char { OpenAmmoArc, OpenReloadRing, OpenFireGate };
struct OverlayHudMenuPlacement {
	bool& enabled;
	int& size;
	int& offsetX;
	int& offsetY;
	OverlayHudSizeRange range;
};
struct OverlayHudRootMenuItem {
	OverlayHudRootAction action;
	int targetPage;
	UiToken labelId;
	const wchar_t* label;
	OverlayHudMenuPlacement placement;
	const OverlayHudEditMenuItem* editItems;
	int editCount;
};
int OverlayHudRootMenuItemCount();
const OverlayHudRootMenuItem* OverlayHudRootMenuItemAt(int subpage, int digit);
const OverlayHudRootMenuItem* OverlayHudRootMenuItemForPage(int page);
bool OverlayHudEditPage(int page);
int OverlayHudEditMenuItemCountForPage(int page);
const OverlayHudEditMenuItem* OverlayHudEditMenuItemAt(const OverlayHudRootMenuItem& page, int subpage, int digit);

bool OverlayHudHubMenuKey(int digit);
bool OverlayHudHubMenuAdjust(int direction);

struct MenuPagePaint;
void OverlayHudHubMenuPaint(MenuPagePaint& ui);
