#include "menu/pages/skeeto_overlay_hud_menu.h"
#include "shared/ui_ids/hud.generated.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "view/skeeto_xhair_runtime.h"

static const OverlayHudRootMenuItem kOverlayHudRootMenuItems[] = {
	{ OverlayHudRootAction::OpenAmmoArc, kMenuPageOverlayAmmo, UiId::OverlayHudAmmoEntry, L"[1] 弹药弧 【进入设置】",
		{ g_overlayHudSettings.ammo.enabled, g_overlayHudSettings.ammo.scale, g_overlayHudSettings.ammo.offsetX,
			g_overlayHudSettings.ammo.offsetY, kOverlayHudAmmoSize },
		kOverlayAmmoEditItems, OverlayHudEditItemCount(kOverlayAmmoEditItems) },
	{ OverlayHudRootAction::OpenReloadRing, kMenuPageOverlayReload, UiId::OverlayHudReloadEntry, L"[2] 换弹环 【进入设置】",
		{ g_overlayHudSettings.reload.enabled, g_overlayHudSettings.reload.size, g_overlayHudSettings.reload.offsetX,
			g_overlayHudSettings.reload.offsetY, kOverlayHudRingSize },
		kOverlayReloadEditItems, OverlayHudEditItemCount(kOverlayReloadEditItems) },
	{ OverlayHudRootAction::OpenFireGate, kMenuPageOverlayFireGate, UiId::OverlayHudFireEntry, L"[3] 换弹 / 开火后摇环 【进入设置】",
		{ g_overlayHudSettings.fire.enabled, g_overlayHudSettings.fire.size, g_overlayHudSettings.fire.offsetX,
			g_overlayHudSettings.fire.offsetY, kOverlayHudRingSize },
		kOverlayFireEditItems, OverlayHudEditItemCount(kOverlayFireEditItems) },
};

int OverlayHudRootMenuItemCount() {
	return static_cast<int>(sizeof(kOverlayHudRootMenuItems) / sizeof(kOverlayHudRootMenuItems[0]));
}

const OverlayHudRootMenuItem* OverlayHudRootMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kOverlayHudRootMenuItems, subpage, digit);
}

const OverlayHudRootMenuItem* OverlayHudRootMenuItemForPage(int page) {
	for (const auto& item : kOverlayHudRootMenuItems)
		if (item.targetPage == page) return &item;
	return nullptr;
}

bool OverlayHudEditPage(int page) {
	return OverlayHudRootMenuItemForPage(page) != nullptr;
}

int OverlayHudEditMenuItemCountForPage(int page) {
	const auto* item = OverlayHudRootMenuItemForPage(page);
	return item ? item->editCount : 0;
}

const OverlayHudEditMenuItem* OverlayHudEditMenuItemAt(const OverlayHudRootMenuItem& page, int subpage, int digit) {
	const int index = subpage * kMenuItemsPerPage + digit - 1;
	return subpage >= 0 && digit >= 1 && digit <= kMenuItemsPerPage && index < page.editCount ? &page.editItems[index] : nullptr;
}

bool OverlayHudHubMenuAdjust(int direction) {
	const auto* page = OverlayHudRootMenuItemForPage(g_menuPage);
	if (!page) return false;
	const auto* item = OverlayHudEditMenuItemAt(*page, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	auto& placement = page->placement;
	const auto& range = placement.range;
	switch (item->action) {
	case OverlayHudEditAction::AdjustSize:
		placement.size = ClampAdd(placement.size, direction * range.step, range.minimum, range.maximum);
		break;
	case OverlayHudEditAction::CycleColor: {
		const bool ammo = g_menuPage == kMenuPageOverlayAmmo;
		int& color = ammo ? g_overlayHudSettings.ammo.cursorColor : g_overlayHudSettings.reload.color;
		color = MenuCycleWrap(color, 0, kOverlayHudColorCount - 1, direction);
		break;
	}
	case OverlayHudEditAction::CycleAmmoSide:
		g_overlayHudSettings.ammo.side = MenuCycleWrap(g_overlayHudSettings.ammo.side, 0, kOverlayHudSideCount - 1, direction);
		g_overlayHudSettings.ammo.offsetX = g_overlayHudSettings.ammo.offsetY = 0;
		break;
	case OverlayHudEditAction::CycleFireSide:
		g_overlayHudSettings.fire.side = MenuCycleWrap(g_overlayHudSettings.fire.side, 0, kOverlayHudSideCount - 1, direction);
		break;
	default: return false;
	}
	SaveSettings();
	return true;
}

bool OverlayHudHubMenuKey(int digit) {
	if (g_menuPage != kMenuPageOverlayHud && !OverlayHudEditPage(g_menuPage)) return false;
	if (digit == 0) {
		MenuNavigate(OverlayHudEditPage(g_menuPage) ? kMenuPageOverlayHud : kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (g_menuPage == kMenuPageOverlayHud) {
		const OverlayHudRootMenuItem* item = OverlayHudRootMenuItemAt(g_menuSub, digit);
		if (!item) return false;
		MenuNavigate(item->targetPage);
	} else {
		const auto* editPage = OverlayHudRootMenuItemForPage(g_menuPage);
		if (!editPage) return false;
		const OverlayHudEditMenuItem* item = OverlayHudEditMenuItemAt(*editPage, g_menuSub, digit);
		if (!item) return false;
		const bool ammo = g_menuPage == kMenuPageOverlayAmmo;
		const bool reload = g_menuPage == kMenuPageOverlayReload;
		const auto& placement = editPage->placement;
		switch (item->action) {
		case OverlayHudEditAction::ToggleEnabled:
			placement.enabled = !placement.enabled;
			break;
		case OverlayHudEditAction::AdjustSize:
			return MenuSelectChoice(digit);
		case OverlayHudEditAction::Reset:
			if (ammo) g_overlayHudSettings.ammo.ResetPlacement();
			else if (reload) g_overlayHudSettings.reload.ResetPlacement();
			else g_overlayHudSettings.fire.ResetPlacement();
			break;
		case OverlayHudEditAction::CycleColor:
			return MenuSelectChoice(digit);
		case OverlayHudEditAction::ToggleReloadHideXhair:
			g_overlayHudSettings.reload.hideCrosshair = !g_overlayHudSettings.reload.hideCrosshair;
			if (!g_overlayHudSettings.reload.hideCrosshair) ReloadOverlayRefreshXhairSuppress();
			break;
		case OverlayHudEditAction::ToggleAmmoText:
			g_overlayHudSettings.ammo.showText = !g_overlayHudSettings.ammo.showText;
			break;
		case OverlayHudEditAction::CycleAmmoSide:
			return MenuSelectChoice(digit);
		case OverlayHudEditAction::CycleFireSide:
			return MenuSelectChoice(digit);
		case OverlayHudEditAction::ToggleFireReload:
			g_overlayHudSettings.fire.showReload = !g_overlayHudSettings.fire.showReload;
			break;
		case OverlayHudEditAction::ToggleFireRecovery:
			g_overlayHudSettings.fire.showFire = !g_overlayHudSettings.fire.showFire;
			break;
		default:
			return false;
		}
		SaveSettings();
	}
	EngClientCmd("play buttons/button14");
	return true;
}
