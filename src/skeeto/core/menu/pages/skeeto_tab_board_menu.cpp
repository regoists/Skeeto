#include "menu/pages/skeeto_tab_board_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "chapstats/skeeto_chapstats_lifecycle.h"
#include "ui_main/skeeto_mainui_battle_capture.h"
#include "chapstats/skeeto_chapstats_score_config.h"
#include "chapstats/skeeto_chapstats_display.h"
#include "chapstats/skeeto_chapstats_model.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "panels/skeeto_panel_draw.h"
#include "menu/pages/skeeto_tab_board_menu_externs.h"

// Transient menu feedback after a verified TAB bind.
int g_tbCmdDone = 0;           // menu [7]/[8]/[9] digit after a verified TAB bind
DWORD g_tbCmdDoneUntil = 0;

static bool TabBoardHubMenuKeyImpl(int digit, int dir);

bool TabBoardHubMenuAdjust(int direction) {
	if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle
		|| g_menuPage == kMenuPageTabBoard || g_menuPage == kMenuPageChapStats || g_menuPage == kMenuPageChapStatsDisplay) {
		if (MenuChoiceDigit()) TabBoardHubMenuKeyImpl(MenuChoiceDigit(), direction);
		return true;
	}
	if (g_menuPage == kMenuPageChapStatsSize) {
		MenuBumpHudScale(g_chapStatsSettings.scale, direction * kHudScaleStep);
		return true;
	}
	if (g_menuPage == kMenuPageChapStatsScoreHud) {
		MenuBumpHudScale(g_chapStatsSettings.scoreHudScale, direction * kHudScaleStep);
		return true;
	}
	return false;
}

bool TabBoardHubMenuKey(int digit) { return TabBoardHubMenuKeyImpl(digit, 0); }

static bool TabBoardHubMenuKeyImpl(int digit, int dir) {
	if (!TabBoardHubMenuPage(g_menuPage)) return false;

	if (g_menuPage == kMenuPageTabBoard) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const TabBoardMenuItem* item = MenuRowAt(kTabBoardMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case TabBoardMenuAction::Toggle:
			TabBoardToggle();
			break;
		case TabBoardMenuAction::AdjustScale:
			if (!dir) return MenuSelectChoice(digit);
			TabBoardDisplay().scale = ClampAdd(TabBoardDisplay().scale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
			TabBoardDisplay().scale = HudClampScale(TabBoardDisplay().scale);
			break;
		case TabBoardMenuAction::OpenStyle:
			MenuNavigate(item->targetPage);
			EngClientCmd("play buttons/button14");
			return true;
		case TabBoardMenuAction::ToggleSiStatus:
			TabBoardDisplay().showSpecialStatus = !TabBoardDisplay().showSpecialStatus;
			break;
		case TabBoardMenuAction::TogglePrimary:
			TabBoardDisplay().showPrimary = !TabBoardDisplay().showPrimary;
			break;
		case TabBoardMenuAction::ToggleSecondary:
			TabBoardDisplay().showSecondary = !TabBoardDisplay().showSecondary;
			break;
		case TabBoardMenuAction::CycleMaxRows: {
			if (!dir) return MenuSelectChoice(digit);
			TabBoardDisplay().maxRows = MenuCycleValue({8, 12, 16, 24, 32}, TabBoardDisplay().maxRows, dir);
			break;
		}
		case TabBoardMenuAction::ToggleResScale:
			TabBoardDisplay().resolutionScale = !TabBoardDisplay().resolutionScale;
			break;
		case TabBoardMenuAction::RestoreTab:
		case TabBoardMenuAction::BindTabSkeeto:
		case TabBoardMenuAction::BindTabVanilla: {
			const char* binding = item->binding;
			char bindCmd[64]{};
			snprintf(bindCmd, sizeof(bindCmd), "bind TAB %s", binding);
			EngClientCmdUnrestricted(bindCmd);
			const char* key = EngLookupBinding(binding);
			const bool ok = key && !_stricmp(key, "TAB");
			if (ok) {
				g_tbCmdDone = digit;
				g_tbCmdDoneUntil = GetTickCount() + 2500u;
			} else {
				g_tbCmdDone = 0;
				g_tbCmdDoneUntil = 0;
			}
			Log("menu: tabBoard %s -> %s", bindCmd, ok ? "ok" : "fail");
			EngClientCmd("play buttons/button14");
			return true;
		}
		default:
			return true;
		}
		SaveSettings();
		Log("menu: tabBoard=%d scale=%d res=%d si=%d rows=%d", TabBoardEnabled() ? 1 : 0,
			TabBoardDisplay().scale, TabBoardDisplay().resolutionScale ? 1 : 0,
			TabBoardDisplay().showSpecialStatus ? 1 : 0, TabBoardDisplay().maxRows);
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageChapStats) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ChapStatsMenuItem* item = MenuRowAt(kChapStatsMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ChapStatsMenuAction::ToggleEnabled:
			g_chapStatsSettings.enabled = !g_chapStatsSettings.enabled;
			MainUiBattleOnStatsPhase(ChapStatsPhase::Reset);
			ChapStatsOnToggle();
			break;
		case ChapStatsMenuAction::ToggleScore:
			g_chapStatsSettings.score = !g_chapStatsSettings.score;
			ChapStatsClearScoreToasts();
			if (g_chapStatsSettings.enabled && g_chapStatsSettings.score) ChapStatsScoreLoad();
			ChapStatsResetPage();
			break;
		case ChapStatsMenuAction::CycleLayout:
			if (!dir) return MenuSelectChoice(digit);
			g_chapStatsSettings.layout = MenuCycleWrap(g_chapStatsSettings.layout, 0, 4, dir);
			ChapStatsInvalidateNameFit();
			break;
		case ChapStatsMenuAction::OpenScoreHud:
		case ChapStatsMenuAction::OpenStyle:
		case ChapStatsMenuAction::OpenSize:
		case ChapStatsMenuAction::OpenDisplay:
			MenuNavigate(item->targetPage);
			EngClientCmd("play buttons/button14");
			return true;
		case ChapStatsMenuAction::CyclePageDuration:
			if (!dir) return MenuSelectChoice(digit);
			g_chapStatsSettings.pageSec = MenuCycleValue({3, 4, 5, 6, 8}, g_chapStatsSettings.pageSec, dir);
			break;
		default:
			return true;
		}
		SaveSettings();
		Log("menu: chapStats=%d rows=%d scale=%d res=%d view=%d layout=%d pageSec=%d score=%d special=%d",
			g_chapStatsSettings.enabled ? 1 : 0, g_chapStatsSettings.maxRows,
			g_chapStatsSettings.scale, g_chapStatsSettings.resScale ? 1 : 0, g_chapStatsSettings.view, g_chapStatsSettings.layout,
			g_chapStatsSettings.pageSec, g_chapStatsSettings.score ? 1 : 0, g_chapStatsSettings.special ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageChapStatsSize) {
		if (digit == 0) {
			MenuNavigate(kMenuPageChapStats);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ChapStatsSizeMenuItem* item = MenuRowAt(kChapStatsSizeMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ChapStatsSizeMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case ChapStatsSizeMenuAction::ToggleResolutionScale:
			g_chapStatsSettings.resScale = !g_chapStatsSettings.resScale;
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageChapStatsDisplay) {
		if (digit == 0) {
			MenuNavigate(kMenuPageChapStats);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ChapStatsDisplayMenuItem* item = MenuRowAt(kChapStatsDisplayMenuItems, g_menuSub, digit);
		if (!item) return true;
		bool clearScorePages = false;
		switch (item->action) {
		case ChapStatsDisplayMenuAction::CycleRows:
			if (!dir) return MenuSelectChoice(digit);
			g_chapStatsSettings.maxRows = MenuCycleValue({4, 8, 12, 16}, g_chapStatsSettings.maxRows, dir);
			break;
		case ChapStatsDisplayMenuAction::CycleView:
			if (!dir) return MenuSelectChoice(digit);
			g_chapStatsSettings.view = MenuCycleWrap(g_chapStatsSettings.view, 0, 2, dir);
			break;
		case ChapStatsDisplayMenuAction::ToggleOverview: g_chapStatsSettings.overview = !g_chapStatsSettings.overview; clearScorePages = true; break;
		case ChapStatsDisplayMenuAction::ToggleKills: g_chapStatsSettings.kills = !g_chapStatsSettings.kills; clearScorePages = true; break;
		case ChapStatsDisplayMenuAction::ToggleDamage: g_chapStatsSettings.damage = !g_chapStatsSettings.damage; clearScorePages = true; break;
		case ChapStatsDisplayMenuAction::ToggleSpecialInfected: g_chapStatsSettings.specialInfected = !g_chapStatsSettings.specialInfected; clearScorePages = true; break;
		case ChapStatsDisplayMenuAction::ToggleTeam: g_chapStatsSettings.team = !g_chapStatsSettings.team; clearScorePages = true; break;
		case ChapStatsDisplayMenuAction::ToggleSpecial: g_chapStatsSettings.special = !g_chapStatsSettings.special; clearScorePages = true; break;
		default:
			return true;
		}
		if (clearScorePages) {
			ChapStatsResetPage();
			ChapStatsClearScoreToasts();
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageChapStatsScoreHud) {
		if (digit == 0) {
			MenuNavigate(kMenuPageChapStats);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ChapStatsScoreHudMenuItem* item = MenuRowAt(kChapStatsScoreHudMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ChapStatsScoreHudMenuAction::ToggleEnabled:
			if (!g_chapStatsSettings.enabled || !g_chapStatsSettings.score) {
				EngClientCmd("play buttons/button10");
				return true;
			}
			g_chapStatsSettings.scoreHud = !g_chapStatsSettings.scoreHud;
			if (!g_chapStatsSettings.scoreHud) ChapStatsClearScoreToasts();
			break;
		case ChapStatsScoreHudMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case ChapStatsScoreHudMenuAction::ResetPosition:
			g_chapStatsSettings.scoreHudAbs = false;
			g_chapStatsSettings.scoreHudOffX = 0;
			g_chapStatsSettings.scoreHudOffY = 0;
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle) {
		const bool tab = g_menuPage == kMenuPageTabBoardStyle;
		if (digit == 0) {
			MenuNavigate(tab ? kMenuPageTabBoard : kMenuPageChapStats);
			EngClientCmd("play buttons/button11");
			return true;
		}
		PanelStyle* st = tab ? &TabBoardDisplay().style : &g_chapStatsSettings.style;
		const PanelStyleMenuItem* item = MenuRowAt(kPanelStyleMenuItems, 0, digit);
		if (!item || !PanelStyleRowEnabled(item->action, st->theme)) return true;
		if (item->choice && !dir) return MenuSelectChoice(digit);
		PanelStyleMenuApply(st, tab ? TabBoardDefaultStyle() : kChapStatsStyleDefault, item->action, dir);
		SaveSettings();
		Log("menu: %s style theme=%d motion=%d bg=%d alpha=%d accent=%d text=%d border=%d zebra=%d",
			tab ? "tabBoard" : "chapStats", int(st->theme), st->motion,
			st->bg, st->alpha, st->accent, st->text, st->border, st->zebra ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}

	return false;
}
