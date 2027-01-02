#include "menu/pages/skeeto_background_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "platform/skeeto_background.h"
#include "settings/skeeto_background_settings.h"
#include "ui_main/skeeto_background_controls.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

static bool BackgroundEngineMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageBackgroundEngine) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const BackgroundEngineMenuItem* item = MenuRowAt(kBackgroundEngineMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case BackgroundEngineMenuAction::ToggleEnabled:
		BackgroundToggleEngine();
		break;
	case BackgroundEngineMenuAction::CycleBackground:
		if (!BackgroundCanSelect()) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		if (!dir) return MenuSelectChoice(digit);
		if (!BackgroundStepAsset(dir)) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		break;
	case BackgroundEngineMenuAction::CycleFit:
		if (!dir) return MenuSelectChoice(digit);
		BackgroundCycleFit(dir);
		break;
	case BackgroundEngineMenuAction::AdjustVolume:
		if (!dir) return MenuSelectChoice(digit);
		BackgroundAdjustVolume(ClampAdd(g_backgroundVolume, dir * 10, 0, 100));
		break;
	case BackgroundEngineMenuAction::ToggleRandomStart:
		BackgroundToggleRandomStart();
		// This menu remembers the new asset immediately. The homepage only changes the option.
		BackgroundRememberAsset(SkeetoBackgroundCurrentId());
		break;
	case BackgroundEngineMenuAction::CycleMp4Advance:
		if (!dir) return MenuSelectChoice(digit);
		BackgroundCycleMp4Advance(dir);
		break;
	case BackgroundEngineMenuAction::ReloadList:
		if (!BackgroundCanSelect()) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		BackgroundReloadAssets();
		break;
	default:
		return true;
	}
	SaveSettings();
	Log("background: enabled=%d random=%d mp4_advance=%d id=%s fit=%d volume=%d count=%d",
		g_optBackgroundEngine ? 1 : 0,
		g_optBackgroundRandomStart ? 1 : 0,
		g_optBackgroundMp4Advance,
		g_backgroundId[0] ? g_backgroundId : "-",
		g_backgroundFit, g_backgroundVolume,
		SkeetoBackgroundCount());
	EngClientCmd("play buttons/button14");
	return true;
}

bool BackgroundEngineMenuKey(int digit) { return BackgroundEngineMenuKeyImpl(digit, 0); }

bool BackgroundEngineMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageBackgroundEngine) return false;
	if (MenuChoiceDigit()) BackgroundEngineMenuKeyImpl(MenuChoiceDigit(), dir);
	return true;
}
