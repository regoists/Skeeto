#include "menu/pages/skeeto_team_hud_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"

int TeamHealthMenuPageCount() {
	return MenuPageCountForItems(SinglePageMenuItemCount(kTeamHealthMenuItems));
}

static bool TeamHealthMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageTeamHealth) return false;
		if (digit == 0) {
			g_menuPage = 11;
			EngClientCmd("play buttons/button11");
			return true;
		}
		const TeamHealthMenuItem* item = SinglePageMenuItemAt(kTeamHealthMenuItems, g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case TeamHealthMenuAction::Toggle:
			g_optTeamHud = !g_optTeamHud;
			break;
		case TeamHealthMenuAction::CycleMoveTarget:
			if (g_teamHudShow == kTeamHudShowSelf)
				g_teamHudSel = kTeamHudSelSelf;
			else
				g_teamHudSel = MenuCycleWrap(g_teamHudSel, 0, kTeamHudSelSelf);
			break;
		case TeamHealthMenuAction::CycleStyle:
			g_teamHudStyle = MenuCycleWrap(g_teamHudStyle, 0, kTeamHudStyleCount - 1);
			break;
		case TeamHealthMenuAction::AdjustScale:
			g_teamHudScale = MenuCycleStep(g_teamHudScale, kTeamHudScaleMin, kTeamHudScaleMax, kTeamHudScaleStep);
			break;
		case TeamHealthMenuAction::AdjustFont:
			g_teamHudFont = MenuCycleStep(g_teamHudFont, kTeamHudFontMin, kTeamHudFontMax, 2);
			break;
		case TeamHealthMenuAction::ResetAllPositions:
			TeamHudResetPos();
			Log("menu: teamhud pos reset (incl self)");
			break;
		case TeamHealthMenuAction::CycleShow:
			g_teamHudShow = MenuCycleWrap(g_teamHudShow, kTeamHudShowAll, kTeamHudShowSelf);
			if (g_teamHudShow == kTeamHudShowSelf)
				g_teamHudSel = kTeamHudSelSelf;
			break;
		case TeamHealthMenuAction::CycleMaxOthers:
			if (g_teamHudShow == kTeamHudShowSelf)
				return true;
			g_teamHudMaxOthers = MenuCycleWrap(g_teamHudMaxOthers, 1, kTeamHudCardMax);
			break;
		default:
			return true;
		}
		if (g_teamHudSel < 0) g_teamHudSel = 0;
		if (g_teamHudSel > kTeamHudSelSelf) g_teamHudSel = kTeamHudSelSelf;
		TeamHudClampStyleScale();
		SaveSettings();
		Log("menu: teamhud=%d show=%d maxOthers=%d sel=%d style=%d scale=%d font=%d self=%d,%d",
			g_optTeamHud ? 1 : 0, g_teamHudShow, g_teamHudMaxOthers, g_teamHudSel, g_teamHudStyle, g_teamHudScale, g_teamHudFont,
			g_selfHudX, g_selfHudY);
		EngClientCmd("play buttons/button14");
		return true;
	
	return false;
}

bool TeamHudMenuKey(int digit) {
	if (TeamHealthMenuKeyImpl(digit)) return true;
	return false;
}

static void MenuBumpHudScaleLocal(int* scale, int delta) {
	if (!scale) return;
	*scale = ClampAdd(*scale, delta, kHudScaleMin, kHudScaleMax);
	*scale = HudClampScale(*scale);
	SaveSettings();
}

static bool TeamHealthMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageTeamHealth) return false;

		if (MenuFontAdjustHeld()) {
			g_teamHudFont = ClampAdd(g_teamHudFont, dir * kHudFontStep, kTeamHudFontMin, kTeamHudFontMax);
			g_teamFontPx = 0;
			SaveSettings();
		} else MenuBumpHudScaleLocal(&g_teamHudScale, dir * kHudScaleStep);
		return true;
}

bool TeamHudMenuAdjust(int dir) {
	if (TeamHealthMenuAdjustImpl(dir)) return true;
	return false;
}

