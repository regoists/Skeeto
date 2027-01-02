#include "menu/pages/skeeto_si_warning_hud_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_hud.h"

static void SiWarningHudResetPos() {
	g_siWarnAbs = false;
	g_siWarnAlign = 4;
	g_siWarnOffX = 0;
	g_siWarnOffY = 72;
}

bool SiWarningHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageSiWarningHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const SiWarningMenuItem* item = MenuRowAt(kSiWarningMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case SiWarningMenuAction::ToggleSpawn:
		g_optClientSiSpawnHud = !g_optClientSiSpawnHud;
		break;
	case SiWarningMenuAction::ToggleProximity:
		g_optClientSiProximityHud = !g_optClientSiProximityHud;
		break;
	case SiWarningMenuAction::CycleStyle:
		return MenuSelectChoice(digit);
	case SiWarningMenuAction::AdjustSize:
		return MenuSelectChoice(digit);
	case SiWarningMenuAction::ResetPosition:
		SiWarningHudResetPos();
		break;
	default:
		return true;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool SiWarningHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageSiWarningHud) return false;
	const auto* selected = MenuRowAt(kSiWarningMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == SiWarningMenuAction::CycleStyle) {
		g_siWarnStyle = g_siWarnStyle ? 0 : 1;
		SaveSettings();
		return true;
	}
	MenuBumpHudScale(g_siWarnScale, dir * kHudScaleStep);
	return true;
}