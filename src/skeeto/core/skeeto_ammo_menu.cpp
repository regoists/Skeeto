#include "skeeto_ammo_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_runtime.h"

void ClampUpgradeAmmoHud() {
	if (g_upgradeAmmoHudAlign < 0) g_upgradeAmmoHudAlign = 0;
	if (g_upgradeAmmoHudAlign > 5) g_upgradeAmmoHudAlign = 5;
	ClampHudAbsCoord(g_upgradeAmmoHudAbs, &g_upgradeAmmoHudOffX, &g_upgradeAmmoHudOffY, -400, 600);
	g_upgradeAmmoHudScale = HudClampScale(g_upgradeAmmoHudScale);
}

int AmmoGfxHudMenuPageCount() {
	return MenuPageCountForItems(SinglePageMenuItemCount(kAmmoGfxHudMenuItems));
}

int UpgradeAmmoHudMenuPageCount() {
	return MenuPageCountForItems(SinglePageMenuItemCount(kUpgradeAmmoHudMenuItems));
}

static bool AmmoGfxHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageAmmoGfxHud) return false;
	if (digit == 0) {
		g_menuPage = 11;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const AmmoGfxHudMenuItem* item = SinglePageMenuItemAt(kAmmoGfxHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case AmmoGfxHudMenuAction::CycleStyle:
		g_ammoGfxStyle = g_ammoGfxStyle == 0 ? 1 : (g_ammoGfxStyle == 1 ? 3 : 0);
		break;
	case AmmoGfxHudMenuAction::AdjustScale:
		g_ammoGfxScale = MenuHudScaleCycle(g_ammoGfxScale, 50, 200, 10);
		break;
	case AmmoGfxHudMenuAction::PosOrReset:
		if (g_ammoGfxStyle == 1) {
			AmmoSegHudResetPos();
		} else if (g_ammoGfxStyle == 3) {
			g_ammoGfxPos = (g_ammoGfxPos + 1) % 4;
		} else return false;
		break;
	default:
		return false;
	}
	ClampAmmoGfxHud();
	SaveSettings();
	Log("menu: ammoGfx style=%d pos=%d scale=%d ox=%d oy=%d",
		g_ammoGfxStyle, g_ammoGfxPos, g_ammoGfxScale, g_ammoSegOffX, g_ammoSegOffY);
	EngClientCmd("play buttons/button14");
	return true;
}

static bool UpgradeAmmoHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageUpgradeAmmoHud) return false;
	if (digit == 0) {
		g_menuPage = 11;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const UpgradeAmmoHudMenuItem* item = SinglePageMenuItemAt(kUpgradeAmmoHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case UpgradeAmmoHudMenuAction::Toggle:
		g_optUpgradeAmmoHud = !g_optUpgradeAmmoHud;
		break;
	case UpgradeAmmoHudMenuAction::AdjustScale:
		g_upgradeAmmoHudScale = MenuHudScaleCycle(g_upgradeAmmoHudScale, kHudScaleMin, kHudScaleMax, kHudScaleStep);
		g_upgradeAmmoHudScale = HudClampScale(g_upgradeAmmoHudScale);
		break;
	case UpgradeAmmoHudMenuAction::ResetPosition:
		UpgradeAmmoHudResetPos();
		break;
	default:
		return false;
	}
	ClampUpgradeAmmoHud();
	SaveSettings();
	Log("menu: upgradeAmmoHud=%d ox=%d oy=%d scale=%d",
		g_optUpgradeAmmoHud ? 1 : 0, g_upgradeAmmoHudOffX, g_upgradeAmmoHudOffY,
		g_upgradeAmmoHudScale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool AmmoHudMenuKey(int digit) {
	if (AmmoGfxHudMenuKeyImpl(digit)) return true;
	return UpgradeAmmoHudMenuKeyImpl(digit);
}

bool AmmoHudMenuAdjust(int dir) {
	if (g_menuPage == kMenuPageAmmoGfxHud) {
		g_ammoGfxScale = ClampAdd(g_ammoGfxScale, dir * 10, 50, 200);
		ClampAmmoGfxHud();
		SaveSettings();
		return true;
	}
	if (g_menuPage == kMenuPageUpgradeAmmoHud) {
		g_upgradeAmmoHudScale = ClampAdd(g_upgradeAmmoHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_upgradeAmmoHudScale = HudClampScale(g_upgradeAmmoHudScale);
		SaveSettings();
		return true;
	}
	return false;
}