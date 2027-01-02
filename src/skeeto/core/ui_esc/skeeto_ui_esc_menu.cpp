#include "ui_esc/skeeto_ui_esc_menu.h"
#include "clientux/system/skeeto_skt_cvar.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool EscUiSetupMenuKey(int digit) {
	if (g_menuPage != kMenuPageEscMenuUi) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageGameUi);
		return true;
	}
	const auto* item = MenuRowAt(kEscUiSetupItems, g_menuSub, digit);
	if (!item) return true;
	if (EscUiSetupChoice(item->action)) return MenuSelectChoice(digit);
	switch (item->action) {
	case EscUiSetupAction::Motion:
		EscUiToggleMotion();
		SaveSettings();
		break;
	case EscUiSetupAction::Remember:
		SktCvarToggleRemember();
		SaveSettings();
		break;
	case EscUiSetupAction::Clear:
		SktCvarClearPins();
		break;
	default:
		EscUiApplySetup(item->action, 0);
		break;
	}
	return true;
}
bool EscUiSetupMenuAdjust(int dir) {
	const auto* item = MenuRowAt(kEscUiSetupItems, g_menuSub, MenuChoiceDigit());
	if (!item) return false;
	if (item->action == EscUiSetupAction::Theme) {
		EscUiApplySetup(item->action, MenuCycleWrap(EscUiTheme(), 0, kEscUiThemeCount - 1, dir));
		SaveSettings();
		return true;
	}
	const auto layout = EscUiSetupAppearance();
	switch (item->action) {
	case EscUiSetupAction::Accent:
		EscUiApplySetup(item->action, MenuCycleWrap(layout.accent, 0, 6, dir));
		break;
	case EscUiSetupAction::Backdrop:
		EscUiApplySetup(item->action, ClampAdd(layout.backdrop, 5 * dir, 0, 100));
		break;
	case EscUiSetupAction::TitleFont:
		EscUiApplySetup(item->action, ClampAdd(layout.titlePx, 4 * dir, 24, 72));
		break;
	case EscUiSetupAction::BodyFont:
		EscUiApplySetup(item->action, ClampAdd(layout.bodyPx, 2 * dir, 18, 42));
		break;
	default:
		return false;
	}
	return true;
}
