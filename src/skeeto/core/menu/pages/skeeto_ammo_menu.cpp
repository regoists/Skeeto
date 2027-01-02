#include "menu/pages/skeeto_ammo_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "shared/skeeto_runtime.h"

static bool AmmoGfxHudMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageAmmoGfxHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const AmmoGfxHudMenuItem* item = MenuRowAt(kAmmoGfxHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case AmmoGfxHudMenuAction::CycleStyle:
		if (!dir) return MenuSelectChoice(digit);
		g_ammoGfxStyle = MenuCycleValue({0, 1, 3}, g_ammoGfxStyle, dir);
		break;
	case AmmoGfxHudMenuAction::AdjustScale:
		if (!dir) return MenuSelectChoice(digit);
		g_ammoGfxScale = ClampAdd(g_ammoGfxScale, dir * 10, 50, 200);
		break;
	case AmmoGfxHudMenuAction::PosOrReset:
		if (g_ammoGfxStyle == 1) {
			AmmoSegHudResetPos();
		} else if (g_ammoGfxStyle == 3) {
			if (!dir) return MenuSelectChoice(digit);
			g_ammoGfxPos = MenuCycleWrap(g_ammoGfxPos, 0, 3, dir);
		} else return false;
		break;
	default:
		return false;
		break;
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
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const UpgradeAmmoHudMenuItem* item = MenuRowAt(kUpgradeAmmoHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case UpgradeAmmoHudMenuAction::Toggle: {
		bool& enabled = g_upgradeAmmoHud.*item->option;
		enabled = !enabled;
		break;
	}
	case UpgradeAmmoHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case UpgradeAmmoHudMenuAction::ResetPosition:
		UpgradeAmmoHudResetPos();
		break;
	default:
		return false;
		break;
	}
	ClampUpgradeAmmoHud();
	SaveSettings();
	Log("menu: upgradeAmmoHud=%d explosive=%d incendiary=%d laser=%d ox=%d oy=%d scale=%d",
		g_upgradeAmmoHud.enabled, g_upgradeAmmoHud.explosive, g_upgradeAmmoHud.incendiary,
		g_upgradeAmmoHud.laser, g_upgradeAmmoHudOffX, g_upgradeAmmoHudOffY, g_upgradeAmmoHudScale);
	EngClientCmd("play buttons/button14");
	return true;
}


// WAVE4_CPP
static bool ExtraAmmoHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageExtraAmmoHud) return false;
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ExtraAmmoHudMenuItem* item = MenuRowAt(kExtraAmmoHudMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case ExtraAmmoHudMenuAction::Toggle:
			g_optAmmoHud = !g_optAmmoHud;
			break;
		case ExtraAmmoHudMenuAction::ToggleClipOnly:
			g_optAmmoHudClipOnly = !g_optAmmoHudClipOnly;
			break;
		case ExtraAmmoHudMenuAction::ToggleSecClip:
			g_optAmmoHudSecClip = !g_optAmmoHudSecClip;
			break;
		case ExtraAmmoHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case ExtraAmmoHudMenuAction::ResetPosition:
			AmmoHudResetPos();
			break;
		default:
			return true;
		}
		ClampAmmoHud();
		SaveSettings();
		Log("menu: ammohud=%d clip_only=%d sec_clip=%d ox=%d oy=%d font=%d",
			g_optAmmoHud ? 1 : 0, g_optAmmoHudClipOnly ? 1 : 0, g_optAmmoHudSecClip ? 1 : 0,
			g_ammoHudOffX, g_ammoHudOffY, g_ammoHudFont);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

bool AmmoHudMenuKey(int digit) {
	if (ExtraAmmoHudMenuKeyImpl(digit)) return true;
	if (AmmoGfxHudMenuKeyImpl(digit, 0)) return true;
	return UpgradeAmmoHudMenuKeyImpl(digit);
}

static bool ExtraAmmoHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageExtraAmmoHud) return false;

		if (MenuFontAdjustHeld()) {
			g_ammoHudFont = ClampAdd(g_ammoHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			g_ammoHudLayoutFont = g_ammoHudFont;
			ClampAmmoHud();
			SaveSettings();
		} else {
			MenuBumpHudScale(g_ammoHudScale, dir * kHudScaleStep);
		}
		return true;
}

bool AmmoHudMenuAdjust(int dir) {
	if (ExtraAmmoHudMenuAdjustImpl(dir)) return true;
	if (g_menuPage == kMenuPageAmmoGfxHud) {
		if (MenuChoiceDigit()) AmmoGfxHudMenuKeyImpl(MenuChoiceDigit(), dir);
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
