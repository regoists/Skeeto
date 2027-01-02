#include "menu/pages/skeeto_team_hud_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"

static bool TeamHealthMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageTeamHealth) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const TeamHealthMenuItem* item = MenuRowAt(kTeamHealthMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case TeamHealthMenuAction::Toggle:
		g_optTeamHud = !g_optTeamHud;
		break;
	case TeamHealthMenuAction::CycleMoveTarget:
		if (!dir && g_teamHudShow != kTeamHudShowSelf) return MenuSelectChoice(digit);
		if (g_teamHudShow != kTeamHudShowSelf)
			g_teamHudSel = MenuCycleWrap(g_teamHudSel, 0, kTeamHudSelSelf, dir);
		break;
	case TeamHealthMenuAction::CycleStyle:
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudStyle = MenuCycleWrap(g_teamHudStyle, 0, kTeamHudStyleCount - 1, dir);
		break;
	case TeamHealthMenuAction::AdjustScale:
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudScale = ClampAdd(g_teamHudScale, dir * kTeamHudScaleStep, kTeamHudScaleMin, kTeamHudScaleMax);
		break;
	case TeamHealthMenuAction::AdjustFont:
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudFont = ClampAdd(g_teamHudFont, dir * kHudFontStep, kTeamHudFontMin, kTeamHudFontMax);
		break;
	case TeamHealthMenuAction::ResetAllPositions:
		TeamHudResetPos();
		Log("menu: teamhud pos reset (incl self)");
		break;
	case TeamHealthMenuAction::CycleShow:
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudShow = MenuCycleWrap(g_teamHudShow, kTeamHudShowAll, kTeamHudShowSelf, dir);
		break;
	case TeamHealthMenuAction::CycleMaxOthers:
		if (g_teamHudShow == kTeamHudShowSelf)
			return true;
		if (!dir) return MenuSelectChoice(digit);
		g_teamHudMaxOthers = ClampAdd(g_teamHudMaxOthers, dir, 1, kTeamHudCardMax);
		break;
	default:
		return true;
	}
	TeamHudNormalizeLayout();
	SaveSettings();
	Log("menu: teamhud=%d show=%d maxOthers=%d sel=%d style=%d scale=%d font=%d self=%d,%d",
		g_optTeamHud ? 1 : 0, g_teamHudShow, g_teamHudMaxOthers, g_teamHudSel, g_teamHudStyle, g_teamHudScale, g_teamHudFont,
		g_selfHudX, g_selfHudY);
	EngClientCmd("play buttons/button14");
	return true;
}

bool TeamHudMenuKey(int digit) {
	return TeamHealthMenuKeyImpl(digit, 0);
}

bool TeamHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageTeamHealth) return false;
	if (MenuChoiceDigit()) TeamHealthMenuKeyImpl(MenuChoiceDigit(), dir);
	return true;
}
