#include "shared/skeeto_runtime.h"
#include "ui_main/skeeto_ui_main_menu.h"
#include "ui_main/skeeto_mainui_paint.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"

bool MainUiSetupMenuKey(int digit) {
	if (g_menuPage != kMenuPageMainMenuUi) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageGameUi);
		return true;
	}
	const auto* item = MenuRowAt(kMainUiSetupItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case MainUiSetupAction::ToggleEnabled:
		MainUiSetEnabled(!g_optMainMenuUi);
		break;
	case MainUiSetupAction::Theme:
	case MainUiSetupAction::Accent:
		return MenuSelectChoice(digit);
	case MainUiSetupAction::ToggleMotion:
		MainUiToggleMotion();
		MainUiSettingsChanged();
		break;
	case MainUiSetupAction::ShowHome:
		if (g_mainUiMenuContext.load(std::memory_order_acquire)) {
			RuntimeEvent("MainUI","menu=home");
			MainUiShowHome();
			MenuForceClose();
		}
		break;
	case MainUiSetupAction::UseNative:
		if (g_mainUiMenuContext.load(std::memory_order_acquire)) {
			RuntimeEvent("MainUI","menu=native");
			MainUiUseNative();
			MenuForceClose();
		}
		break;
	case MainUiSetupAction::ToggleFixedShortcuts:
		g_mainUiShortcuts.fixed = !g_mainUiShortcuts.fixed;
		MainUiInvalidateBindings();
		g_mainUiHotkeySeed = true;
		MainUiSettingsChanged();
		break;
	}
	return true;
}

bool MainUiSetupMenuAdjust(int dir) {
	const auto* item = MenuRowAt(kMainUiSetupItems, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	switch (item->action) {
	case MainUiSetupAction::Theme:
		MainUiSetTheme(MenuCycleWrap(MainUiTheme(), 0, kMainUiThemeCount - 1, dir));
		break;
	case MainUiSetupAction::Accent:
		g_mainUiAccent = MenuCycleWrap(g_mainUiAccent, 0, kMainUiAccentCount - 1, dir);
		break;
	default:
		return false;
	}
	MainUiSettingsChanged();
	return true;
}
