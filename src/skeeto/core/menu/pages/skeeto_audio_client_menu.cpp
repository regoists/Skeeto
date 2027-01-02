#include "menu/pages/skeeto_audio_client_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_clientux_settings.h"

static bool AudioClientMenuKeyImpl(int digit, int dir);

bool AudioClientMenuAdjust(int direction) {
	if (g_menuPage == kMenuPageGunFeel) {
		if (MenuChoiceDigit()) AudioClientMenuKeyImpl(MenuChoiceDigit(), direction);
		return true;
	}
	return false;
}

bool AudioClientMenuKey(int digit) { return AudioClientMenuKeyImpl(digit, 0); }

static bool AudioClientMenuKeyImpl(int digit, int dir) {
	if (g_menuPage == kMenuPageGunFeel) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCombatVisual);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const GunFeelMenuItem* item = MenuRowAt(kGunFeelMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case GunFeelMenuAction::ToggleEnabled:
			AudioToggleGunFeel();
			break;
		case GunFeelMenuAction::CyclePreset:
			if (!dir) return MenuSelectChoice(digit);
			g_gunFeel.preset = MenuCycleWrap(g_gunFeel.preset, 0, GunFeelSettings::kLastPreset, dir);
			break;
		case GunFeelMenuAction::AdjustGain:
			if (!dir) return MenuSelectChoice(digit);
			g_gunFeel.gain = ClampAdd(g_gunFeel.gain, dir * 5, 0, 100);
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageDspLock) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSoundVolume);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const DspLockMenuItem* item = MenuRowAt(kDspLockMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case DspLockMenuAction::ToggleLock:
			AudioToggleDspLock();
			Log("menu: clientDspLock=%d", g_optClientDspLock ? 1 : 0);
			break;
		case DspLockMenuAction::ToggleOff:
			DspLockToggleOff();
			Log("menu: clientDspOff=%d", g_optClientDspOff ? 1 : 0);
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}