#include "menu/pages/skeeto_last_music_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool LastMusicMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageLastMusic) return false;
	const auto* item = MenuRowAt(kLastMusicMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	switch (item->action) {
	case LastMusicMenuAction::CycleVolumeStep:
	case LastMusicMenuAction::CycleMode:
		if (LastMusicApplyMenuAction(item->action, direction)) SaveSettings();
		break;
	case LastMusicMenuAction::AdjustVolume:
	case LastMusicMenuAction::SelectNoticeSize:
		LastMusicAdjustSelected(direction);
		break;
	default: return false;
	}
	return true;
}

bool LastMusicMenuKey(int digit) {
	if (g_menuPage != kMenuPageLastMusic) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageSkeetoScript);
		return true;
	}
	const LastMusicMenuItem* item = MenuRowAt(kLastMusicMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case LastMusicMenuAction::CycleVolumeStep:
	case LastMusicMenuAction::CycleMode:
	case LastMusicMenuAction::AdjustVolume:
	case LastMusicMenuAction::SelectNoticeSize:
		LastMusicApplyMenuAction(item->action);
		return MenuSelectChoice(digit);
	default: break;
	}
	if (LastMusicApplyMenuAction(item->action)) SaveSettings();
	return true;
}