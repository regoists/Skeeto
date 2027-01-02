#include "menu/pages/skeeto_stock_hud_menu.h"
#include "hud/satellite/skeeto_killstreak_hud.h"
#include "hud/satellite/skeeto_killstreak_hud_externs.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "hud/satellite/skeeto_hud.h"

bool StockHudMenuKey(int digit) {
	if (g_menuPage == kMenuPageHideVanillaHud) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const HideVanillaHudMenuItem* item = MenuRowAt(kHideVanillaHudMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case HideVanillaHudMenuAction::ToggleTeam: HudHideToggle(HudHidePart::Team); break;
		case HideVanillaHudMenuAction::ToggleWep: HudHideToggle(HudHidePart::Weapon); break;
		case HideVanillaHudMenuAction::TogglePickup: HudHideToggle(HudHidePart::Pickup); break;
		case HideVanillaHudMenuAction::ToggleProgress: HudHideToggle(HudHidePart::Progress); break;
		case HideVanillaHudMenuAction::ToggleTips: HudHideToggle(HudHidePart::Tips); break;
		case HideVanillaHudMenuAction::ToggleAllCore: HudHideToggle(HudHidePart::Core); break;
		default: return true;
		}
		SaveSettings();
		Log("menu: hudHide team=%d wep=%d pickup=%d progress=%d tips=%d",
			HudHideOptions().team ? 1 : 0, HudHideOptions().weapon ? 1 : 0, HudHideOptions().pickup ? 1 : 0,
			HudHideOptions().progress ? 1 : 0, HudHideOptions().tips ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageEmsHud) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const EmsHudMenuItem* item = MenuRowAt(kEmsHudMenuItems, g_menuSub, digit);
		if (!item) return true;
		if (item->action != EmsHudMenuAction::ToggleHideScript) return true;
		HudHideSetScriptHidden(!HudHideOptions().script);
		SaveSettings();
		Log("menu: hudHideScript=%d", HudHideOptions().script ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}

bool KillStreakHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageKillStreakHud) return false;
	const auto* selected = MenuRowAt(kKillStreakHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == KillStreakHudMenuAction::CycleWindow) {
		CycleKillStreakWindow(dir);
		KillStreakHudClear();
		SaveSettings();
	} else if (selected && selected->action == KillStreakHudMenuAction::CycleStyle) {
		CycleKillStreakHudStyle(dir);
		SaveSettings();
	} else if ((GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0) {
		g_killStreakHudFontCount = ClampAdd(g_killStreakHudFontCount, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		g_killStreakCountFont = 0;
		HudClampFont(&g_killStreakHudFontCount);
		SaveSettings();
	} else if (MenuFontAdjustHeld()) {
		g_killStreakHudFontTitle = ClampAdd(g_killStreakHudFontTitle, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		g_killStreakTitleFont = 0;
		HudClampFont(&g_killStreakHudFontTitle);
		SaveSettings();
	} else {
		MenuBumpHudScale(g_killStreakHudScale, dir * kHudScaleStep);
	}
	return true;
}

bool KillStreakHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageKillStreakHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const KillStreakHudMenuItem* item = MenuRowAt(kKillStreakHudMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case KillStreakHudMenuAction::Toggle:
		g_optKillStreakHud = !g_optKillStreakHud;
		if (!g_optKillStreakHud) KillStreakHudClear();
		break;
	case KillStreakHudMenuAction::CycleWindow:
		return MenuSelectChoice(digit);
	case KillStreakHudMenuAction::ToggleSound:
		if (!g_optKillStreakSound) {
			if (!KillStreakSoundPick(false)) {
				Log("menu: no streak mp3 in sound/skeeto/streak");
				EngClientCmd("play buttons/button10");
				return true;
			}
			g_optKillStreakSound = true;
		} else {
			g_optKillStreakSound = false;
		}
		break;
	case KillStreakHudMenuAction::CycleSoundFile:
		if (!KillStreakSoundPick(true)) {
			Log("menu: no streak mp3 in sound/skeeto/streak");
			EngClientCmd("play buttons/button10");
			return true;
		}
		if (g_optKillStreakSound) PlayHitSound(g_killStreakSound);
		break;
	case KillStreakHudMenuAction::CycleStyle:
		return MenuSelectChoice(digit);
	case KillStreakHudMenuAction::ResetPosition:
		KillStreakHudResetPos();
		Log("menu: kill streak hud pos reset");
		break;
	case KillStreakHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	default:
		return true;
	}
	SaveSettings();
	Log("menu: killStreakHud=%d window=%d sound=%d file=%s ox=%d oy=%d",
		g_optKillStreakHud ? 1 : 0, g_killStreakWindowSec, g_optKillStreakSound ? 1 : 0,
		g_killStreakSound, g_killStreakHudOffX, g_killStreakHudOffY);
	EngClientCmd("play buttons/button14");
	return true;
}