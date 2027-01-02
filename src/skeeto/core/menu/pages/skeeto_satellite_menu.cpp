#include "menu/pages/skeeto_satellite_menu.h"
#include "clientux/system/skeeto_throw_land.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_interact_hud.h"
#include "hud/satellite/skeeto_revive_hud.h"
#include "shared/skeeto_runtime.h"
#include "view/skeeto_xhair_palette.h"

bool ControlHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageControlHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ControlHudMenuItem* item = MenuRowAt(kControlHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ControlHudMenuAction::Toggle:
		g_capHudSettings.enabled = !g_capHudSettings.enabled;
		break;
	case ControlHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case ControlHudMenuAction::ResetPosition:
		CapHudResetPos();
		break;
	case ControlHudMenuAction::CycleCapHunter:
	case ControlHudMenuAction::CycleCapJockey:
	case ControlHudMenuAction::CycleCapSmoker:
	case ControlHudMenuAction::CycleCapCharger:
		return MenuSelectChoice(digit);
	default:
		return false;
		break;
	}
	ClampCapHud();
	SaveSettings();
	Log("menu: caphud=%d ox=%d oy=%d font=%d",
		g_capHudSettings.enabled ? 1 : 0, g_capHudSettings.offsetX, g_capHudSettings.offsetY, g_capHudSettings.font);
	EngClientCmd("play buttons/button14");
	return true;
}

bool RescueProgressHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageRescueProgressHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const PosScaleHudMenuItem* item = MenuRowAt(kRescueProgressHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case PosScaleHudMenuAction::Toggle:
		g_optReviveHud = !g_optReviveHud;
		break;
	case PosScaleHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case PosScaleHudMenuAction::ResetPosition:
		ReviveHudResetPos();
		break;
	default:
		return false;
		break;
	}
	ClampReviveHud();
	SaveSettings();
	Log("menu: revivehud=%d ox=%d oy=%d font=%d",
		g_optReviveHud ? 1 : 0, g_revHudOffX, g_revHudOffY, g_revHudFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool InteractHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageInteractHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const InteractHudMenuItem* item = MenuRowAt(kInteractHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InteractHudMenuAction::Toggle:
		g_optInteractHud = !g_optInteractHud;
		break;
	case InteractHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InteractHudMenuAction::CycleStyle:
		return MenuSelectChoice(digit);
	case InteractHudMenuAction::ResetPosition:
		InteractHudResetPos();
		break;
	default:
		return false;
		break;
	}
	ClampInteractHud();
	SaveSettings();
	Log("menu: interacthud=%d ox=%d oy=%d font=%d scale=%d",
		g_optInteractHud ? 1 : 0, g_interactHudOffX, g_interactHudOffY,
		g_interactHudFont, g_interactHudScale);
	EngClientCmd("play buttons/button14");
	return true;
}


// WAVE4_CPP
static bool AdrenalineHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageAdrenalineHud) return false;
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const AdrenalineHudMenuItem* item = MenuRowAt(kAdrenalineHudMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case AdrenalineHudMenuAction::Toggle:
			g_optAdrenHud = !g_optAdrenHud;
			break;
		case AdrenalineHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case AdrenalineHudMenuAction::ResetPosition:
			AdrenHudResetPos();
			Log("menu: adrenhud pos reset");
			break;
		default:
			return true;
		}
		ClampAdrenHud();
		SaveSettings();
		Log("menu: adrenhud=%d ox=%d oy=%d font=%d",
			g_optAdrenHud ? 1 : 0, g_adrenHudOffX, g_adrenHudOffY, g_adrenHudFont);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

static bool ShoveHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageShoveHud) return false;
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ShoveHudMenuItem* item = MenuRowAt(kShoveHudMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case ShoveHudMenuAction::Toggle:
			g_optShoveHud = !g_optShoveHud;
			break;
		case ShoveHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case ShoveHudMenuAction::ToggleTexture:
			return MenuSelectChoice(digit);
		case ShoveHudMenuAction::ResetPosition:
			ShoveHudResetPos();
			Log("menu: shovehud pos reset");
			break;
		default:
			return true;
		}
		ClampShoveHud();
		SaveSettings();
		Log("menu: shovehud=%d ox=%d oy=%d font=%d",
			g_optShoveHud ? 1 : 0, g_shoveHudOffX, g_shoveHudOffY, g_shoveHudFont);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

static bool HazardHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageHazardHud) return false;
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const HazardHudMenuItem* item = MenuRowAt(kHazardHudMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case HazardHudMenuAction::ToggleMolotov:
			g_optHazMolotov = !g_optHazMolotov;
			if (!g_optHazMolotov) HazHudClearKind(kHazMolotov);
			break;
		case HazardHudMenuAction::ToggleBile:
			g_optHazBileJar = !g_optHazBileJar;
			if (!g_optHazBileJar) HazHudClearKind(kHazBileGround);
			break;
		case HazardHudMenuAction::ToggleSpitter:
			g_optHazSpitter = !g_optHazSpitter;
			if (!g_optHazSpitter) HazHudClearKind(kHazSpitGround);
			break;
		case HazardHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case HazardHudMenuAction::ResetPosition:
			HazHudResetPos();
			break;
		default:
			return true;
		}
		ClampHazHud();
		SaveSettings();
		Log("menu: haz mol=%d bile=%d spit=%d ox=%d oy=%d font=%d",
			g_optHazMolotov ? 1 : 0, g_optHazBileJar ? 1 : 0, g_optHazSpitter ? 1 : 0,
			g_hazHudOffX, g_hazHudOffY, g_hazHudFont);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

bool AdrenalineHudMenuKey(int digit) { return AdrenalineHudMenuKeyImpl(digit); }

bool ShoveHudMenuKey(int digit) { return ShoveHudMenuKeyImpl(digit); }

bool HazardHudMenuKey(int digit) { return HazardHudMenuKeyImpl(digit); }

static bool AdrenalineHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageAdrenalineHud) return false;

		if (MenuFontAdjustHeld()) {
			g_adrenHudFont = ClampAdd(g_adrenHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			AdrenHudInvalidateFont();
			ClampAdrenHud();
			SaveSettings();
		} else MenuBumpHudScale(g_adrenHudScale, dir * kHudScaleStep);
		return true;
}

static bool ShoveHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageShoveHud) return false;
	const auto* selected = MenuRowAt(kShoveHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == ShoveHudMenuAction::ToggleTexture) {
		g_shoveHudTexture = !g_shoveHudTexture;
		SaveSettings();
		return true;
	}

		if (MenuFontAdjustHeld()) {
			g_shoveHudFont = ClampAdd(g_shoveHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			ShoveHudInvalidateFont();
			ClampShoveHud();
			SaveSettings();
		} else MenuBumpHudScale(g_shoveHudScale, dir * kHudScaleStep);
		return true;
}

static bool HazardHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageHazardHud) return false;

		if (MenuFontAdjustHeld()) {
			g_hazHudFont = ClampAdd(g_hazHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			HazHudInvalidateFont();
			ClampHazHud();
			SaveSettings();
		} else MenuBumpHudScale(g_hazHudScale, dir * kHudScaleStep);
		return true;
}




// WAVE5_CPP
static bool FireGateHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageFireGateHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const FireGateHudMenuItem* item = MenuRowAt(kFireGateHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case FireGateHudMenuAction::Toggle:
		g_optFireGateHud = !g_optFireGateHud;
		break;
	case FireGateHudMenuAction::CycleSize:
		return MenuSelectChoice(digit);
	case FireGateHudMenuAction::ResetPosition:
		FireGateHudResetPos();
		break;
	case FireGateHudMenuAction::CycleSide:
		return MenuSelectChoice(digit);
	case FireGateHudMenuAction::ToggleReload:
		g_fireGateHudReload = !g_fireGateHudReload;
		break;
	case FireGateHudMenuAction::ToggleFire:
		g_fireGateHudFire = !g_fireGateHudFire;
		break;
	default:
		return false;
	}
	ClampFireGateHud();
	SaveSettings();
	Log("menu: firegatehud=%d ox=%d oy=%d size=%d side=%d",
		g_optFireGateHud ? 1 : 0, g_fireGateHudOffX, g_fireGateHudOffY, g_fireGateHudSize,
		g_fireGateHudSide);
	EngClientCmd("play buttons/button14");
	return true;
}

static bool FireGateHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageFireGateHud) return false;
	const auto* selected = MenuRowAt(kFireGateHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == FireGateHudMenuAction::CycleSide)
		g_fireGateHudSide = MenuCycleWrap(g_fireGateHudSide, 0, 3, dir);
	else
		g_fireGateHudSize = ClampAdd(g_fireGateHudSize, dir * 4, 36, 180);
	ClampFireGateHud();
	SaveSettings();
	return true;
}

bool FireGateHudMenuKey(int digit) { return FireGateHudMenuKeyImpl(digit); }

bool SatelliteHudMenuAdjust(int dir) {
	if (AdrenalineHudMenuAdjustImpl(dir)) return true;
	if (ShoveHudMenuAdjustImpl(dir)) return true;
	if (HazardHudMenuAdjustImpl(dir)) return true;
	if (FireGateHudMenuAdjustImpl(dir)) return true;
	if (g_menuPage == kMenuPageControlHud) {
		const auto* selected = MenuRowAt(kControlHudMenuItems, g_menuSub, MenuChoiceDigit());
		if (selected && selected->action >= ControlHudMenuAction::CycleCapHunter
			&& selected->action <= ControlHudMenuAction::CycleCapCharger) {
			const int slot = static_cast<int>(selected->action) - static_cast<int>(ControlHudMenuAction::CycleCapHunter);
			auto& color = g_capHudSettings.colors[slot];
			color = MenuCycleWrap(color, 0, kXhairColorCount - 1, dir);
			ClampCapHud();
			SaveSettings();
		} else if (MenuFontAdjustHeld()) {
			g_capHudSettings.font = ClampAdd(g_capHudSettings.font, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			CapHudInvalidateFont();
			ClampCapHud();
			SaveSettings();
		} else {
			g_capHudSettings.scale = ClampAdd(g_capHudSettings.scale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
			g_capHudSettings.scale = HudClampScale(g_capHudSettings.scale);
			SaveSettings();
		}
		return true;
	}
	if (g_menuPage == kMenuPageRescueProgressHud) {
		if (MenuFontAdjustHeld()) {
			g_revHudFont = ClampAdd(g_revHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			ReviveHudInvalidateFont();
			ClampReviveHud();
			SaveSettings();
		} else {
			g_revHudScale = ClampAdd(g_revHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
			g_revHudScale = HudClampScale(g_revHudScale);
			SaveSettings();
		}
		return true;
	}
	if (g_menuPage == kMenuPageInteractHud) {
		const auto* selected = MenuRowAt(kInteractHudMenuItems, g_menuSub, MenuChoiceDigit());
		if (selected && selected->action == InteractHudMenuAction::CycleStyle)
			g_selfInteractionStyle = interaction_hud::NextStyle(g_selfInteractionStyle, dir);
		else
			g_interactHudScale = ClampAdd(g_interactHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		SaveSettings();
		return true;
	}
	return false;
}
