#include "menu/pages/skeeto_custom_hud_hub_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "settings/skeeto_hud_visibility.h"
#include "hud/shared/skeeto_hud_layout.h"

bool CustomHudHubMenuKey(int digit) {
	const auto page = HudSuiteLookup(g_menuPage);
	if (page.count) {
		if (digit == 0) {
			MenuNavigate(page.parent);
			EngClientCmd("play buttons/button11");
		} else if (digit > 0 && digit <= kMenuItemsPerPage) {
			const int index = g_menuSub * kMenuItemsPerPage + digit - 1;
			if (index < 0 || index >= page.count) return true;
			const auto item = page.row(index);
			if (item.targetPage >= 0) MenuNavigate(item.targetPage);
			else {
				if (item.part == kHudSuiteSiCount)
					HudSuiteSiCountFlag(page.suite) = !HudSuiteSiCountFlag(page.suite);
				else if (item.part == kHudSuiteMission)
					HudSuiteMissionFlag(page.suite) = !HudSuiteMissionFlag(page.suite);
				else if (item.part < 0)
					g_hudSuite = g_hudSuite == page.suite ? HudSuite::Off : page.suite;
				else
					HudSuiteMask(page.suite) ^= 1 << item.part;
				SaveSettings();
			}
			EngClientCmd("play buttons/button14");
		}
		return true;
	}
	if (g_menuPage == kMenuPageHudSteamAvatars) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
		} else if (const auto* row = MenuRowAt(kHudSteamAvatarMenuItems, g_menuSub, digit)) {
			*row->enabled = !*row->enabled;
			SaveSettings();
			EngClientCmd("play buttons/button14");
		}
		return true;
	}
	if (g_menuPage != kMenuPageCustomHudHub) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (digit < 1 || digit > kCustomHudMenuItemsPerPage) return false;
	const int displayIndex = g_menuSub * kCustomHudMenuItemsPerPage + (digit - 1);
	if (displayIndex < 0 || displayIndex >= CustomHudMenuItemCount()) return false;
	const CustomHudMenuItem& item = kCustomHudMenu[displayIndex];
	switch (item.action) {
	case CustomHudMenuAction::ReloadUi:
		g_sktUiReloadRequest = true;
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::ReloadVideoMode:
		g_sktUiVideoRequest = true;
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::ToggleHideAllCustomHud:
		g_optHideAllCustomHud = !g_optHideAllCustomHud;
		SaveSettings();
		Log("menu: hideAllCustomHud=%d", g_optHideAllCustomHud ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::TogglePauseSampling:
		g_optPauseSampling = !g_optPauseSampling;
		SaveSettings();
		Log("menu: pauseSampling=%d", g_optPauseSampling ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::AdjustNudgeStep:
		return MenuSelectChoice(digit);
	case CustomHudMenuAction::ToggleHudResolutionScale:
		g_optHudResolutionScale = !g_optHudResolutionScale;
		HudRefreshResolutionScale();
		SaveSettings();
		Log("menu: hudResolutionScale=%d pct=%d", g_optHudResolutionScale ? 1 : 0, g_hudResolutionScalePct);
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::OpenSettings:
	case CustomHudMenuAction::OpenTabBoard:
	case CustomHudMenuAction::OpenChapterStats:
		MenuNavigate(item.targetPage);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return false;
	}
}

void CustomHudHubMenuAdjust(int dir) {
	const int digit = MenuChoiceDigit();
	const int index = g_menuSub * kCustomHudMenuItemsPerPage + digit - 1;
	if (!digit || index < 0 || index >= CustomHudMenuItemCount()
		|| kCustomHudMenu[index].action != CustomHudMenuAction::AdjustNudgeStep) return;
	const int step = ClampAdd(g_hudNudgeStep, dir, 1, kHudNudgeMax);
	if (step != g_hudNudgeStep) {
		g_hudNudgeStep = step;
		SaveSettings();
	}
}
