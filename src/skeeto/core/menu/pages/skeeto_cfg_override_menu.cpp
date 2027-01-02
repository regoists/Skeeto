#include "menu/pages/skeeto_cfg_override_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "bus/skeeto_hub_menu_externs.h"

static bool CfgOverrideMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageCfgOverride) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageClientConvenience);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const CfgOverrideMenuItem* item = MenuRowAt(kCfgOverrideMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case CfgOverrideMenuAction::ToggleEnabled:
		g_optCfgOverride = !g_optCfgOverride;
		if (!g_optCfgOverride && g_optCfgOverrideRestore) CfgOvRestoreTouched();
		else if (g_optCfgOverride) { CfgOvLoadCurrent(); CfgOvApply(false); }
		break;
	case CfgOverrideMenuAction::CyclePreset:
		if (!dir) return MenuSelectChoice(digit);
		if (!CfgOvCycle(dir)) { EngClientCmd("play buttons/button10"); return true; }
		break;
	case CfgOverrideMenuAction::RescanPresets:
		CfgOvScanPresets();
		CfgOvLoadCurrent();
		break;
	case CfgOverrideMenuAction::ApplyNow:
		if (!g_cfgOverridePreset[0]) { EngClientCmd("play buttons/button10"); return true; }
		g_optCfgOverride = true;
		CfgOvApply(false);
		break;
	case CfgOverrideMenuAction::ToggleRestore:
		g_optCfgOverrideRestore = !g_optCfgOverrideRestore;
		break;
	default:
		return false;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool CfgOverrideMenuKey(int digit) { return CfgOverrideMenuKeyImpl(digit, 0); }

bool CfgOverrideMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageCfgOverride) return false;
	if (MenuChoiceDigit()) CfgOverrideMenuKeyImpl(MenuChoiceDigit(), dir);
	return true;
}
