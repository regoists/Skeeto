#include "menu/pages/skeeto_safe_music_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool SafeMusicMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageSafeMusic) return false;
	const auto* item = MenuRowAt(kSafeMusicMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	switch (item->action) {
	case SafeMusicMenuAction::CycleVolumeStep:
	case SafeMusicMenuAction::ToggleRandom:
		if (SafeMusicApplyMenuAction(item->action, direction)) SaveSettings();
		break;
	case SafeMusicMenuAction::AdjustVolume:
		SafeMusicAdjustVolume(direction * SafeMusicOptions().volumeStep);
		break;
	default: return false;
	}
	return true;
}

bool SafeMusicMenuKey(int digit) {
	if (g_menuPage != kMenuPageSafeMusic && g_menuPage != kMenuPageSafeMusicList) return false;

	if (digit == 0) {
		MenuNavigate(g_menuPage == kMenuPageSafeMusicList ? kMenuPageSafeMusic : kMenuPageCombatVisual);
		SafeMusicLeaveMenu();
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (g_menuPage == kMenuPageSafeMusicList) {
		const int index = SafeMusicTrackIndexAt(g_menuSub, digit);
		if (index >= 0) {
			SafeMusicSelectTrack(index);
			MenuNavigate(kMenuPageSafeMusic);
			SaveSettings();
			EngClientCmd("play buttons/button14");
		}
		return true;
	}
	const SafeMusicMenuItem* item = MenuRowAt(kSafeMusicMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case SafeMusicMenuAction::OpenTrackList:
		MenuNavigate(kMenuPageSafeMusicList);
		break;
	default:
		break;
	}
	switch (item->action) {
	case SafeMusicMenuAction::CycleVolumeStep:
	case SafeMusicMenuAction::ToggleRandom:
	case SafeMusicMenuAction::AdjustVolume:
		return MenuSelectChoice(digit);
	default: break;
	}
	if (SafeMusicApplyMenuAction(item->action)) SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}