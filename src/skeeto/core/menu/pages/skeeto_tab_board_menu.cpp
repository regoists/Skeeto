#include "menu/pages/skeeto_tab_board_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "tab/skeeto_tab_board_state.h"
#include "chapstats/skeeto_chapstats_event_state.h"
#include "settings/skeeto_chapstats_settings.h"
#include "tab/skeeto_tab_board.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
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

void TabBoardHubMenuPaint(MenuPagePaint& ui) {
	if (!TabBoardHubMenuPage(g_menuPage)) return;
	wchar_t buf[192]{};
	if (g_menuPage == kMenuPageTabBoard) {

		swprintf_s(buf, 192, UiText(UiId::TabBoardSetupTitle, L"TAB 计分面板 HUD 设置  v%s"), SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		const bool doneLive = g_tbCmdDone && g_tbCmdDoneUntil && (LONG)(GetTickCount() - g_tbCmdDoneUntil) < 0;
		const wchar_t* done = UiText(UiId::TabBoardCmdDone, L"【已执行】");
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::TabBoardSetupHint, L"在游戏中打开本页时，屏幕中央会用本局实时数据预览面板。"),
		    MenuHintGap());
		y += 4;
		for (int i = MenuRowBegin(kTabBoardMenuItems, g_menuSub); i < MenuRowEnd(kTabBoardMenuItems, g_menuSub);
		    ++i) {
			const int digit = MenuRowDigit(i);
			const auto& row = kTabBoardMenuItems[i];
			MenuRowStyle rowColor = ui.cText;
			switch (row.action) {
			case TabBoardMenuAction::Toggle:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), MenuOnOff(TabBoardEnabled()));
				rowColor = MenuToggleStyle(TabBoardEnabled());
				break;
			case TabBoardMenuAction::AdjustScale:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), TabBoardDisplay().scale);
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			case TabBoardMenuAction::OpenStyle:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), digit);
				break;
			case TabBoardMenuAction::ToggleSiStatus:
				swprintf_s(buf, 192, UiText(row.label, row.chinese),
				    MenuOnOff(TabBoardDisplay().showSpecialStatus));
				rowColor = MenuToggleStyle(TabBoardDisplay().showSpecialStatus);
				break;
			case TabBoardMenuAction::TogglePrimary:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), MenuOnOff(TabBoardDisplay().showPrimary));
				rowColor = MenuToggleStyle(TabBoardDisplay().showPrimary);
				break;
			case TabBoardMenuAction::ToggleSecondary:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), MenuOnOff(TabBoardDisplay().showSecondary));
				rowColor = MenuToggleStyle(TabBoardDisplay().showSecondary);
				break;
			case TabBoardMenuAction::CycleMaxRows:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), TabBoardDisplay().maxRows);
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			case TabBoardMenuAction::ToggleResScale:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), MenuOnOff(TabBoardDisplay().resolutionScale));
				rowColor = MenuToggleStyle(TabBoardDisplay().resolutionScale);
				break;
			case TabBoardMenuAction::RestoreTab:
			case TabBoardMenuAction::BindTabSkeeto:
			case TabBoardMenuAction::BindTabVanilla:
				swprintf_s(buf, 192, L"%s%s", UiText(row.label, row.chinese),
				    doneLive && g_tbCmdDone == digit ? done : L"");
				rowColor = doneLive && g_tbCmdDone == digit ? RGB(120, 220, 140) : ui.cText;
				break;
			default:
				buf[0] = L'\0';
				rowColor = ui.cMuted;
				break;
			}
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, rowColor, buf);
			y += lh;
			switch (row.action) {
			case TabBoardMenuAction::Toggle:
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::TabBoardBindHint,
				        L"    在「编辑按键」中可分别绑定单击显示 Skeeto、双击显示原版，或单击显示原版、双击显示 Skeeto；也可用下面的选项直接绑定 TAB。面板关闭或隐藏全部 HUD 时，按键回退为原版计分板。卸载前用 [7] 恢复 TAB。"),
				    MenuHintGap());
				break;
			case TabBoardMenuAction::ToggleSiStatus:
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::TabBoardSiStatusHint,
				        L"    开：战役也列出存活的 AI 特感；对抗显示感染者的类型、血量与状态。关：对抗只列真人感染者的名字、延迟与击杀，战役不列特感。"),
				    MenuHintGap());
				break;
			case TabBoardMenuAction::ToggleResScale:
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::TabBoardResScaleHint,
				        L"    本面板单独按屏幕高度缩放（默认开）。与自定义 HUD 总开关互不叠加：总开关开时共用同一套比例，关时本项仍可单独放大。"),
				    MenuHintGap());
				break;
			case TabBoardMenuAction::BindTabVanilla:
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::TabBoardDataHint,
				        L"    击杀每回合清零。确认闲置归属后，接管人机新增的击杀计入本人。人机延迟栏显示 BOT。Steam 头像首次加载可能稍慢。"),
				    MenuHintGap());
				break;
			default:
				break;
			}
		}
		ui.Footer();

	} else if (g_menuPage == kMenuPageChapStats) {

		swprintf_s(buf, 192, UiText(UiId::ChapStatsSetupTitle, L"章节结算面板 HUD 设置  v%s"), SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::ChapStatsSetupHint,
		        L"普通章节过关时冻结本章统计，在过图画面显示；新章节开始后自动关闭。终章、救援离开和团灭重开的那次尝试不结算。在游戏中打开本页可预览。"),
		    MenuHintGap());
		y += 2;
		for (int i = MenuRowBegin(kChapStatsMenuItems, g_menuSub); i < MenuRowEnd(kChapStatsMenuItems, g_menuSub);
		    ++i) {
			const int digit = MenuRowDigit(i);
			const auto& row = kChapStatsMenuItems[i];
			MenuRowStyle rowColor = ui.cText;
			switch (row.action) {
			case ChapStatsMenuAction::ToggleEnabled:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), MenuOnOff(g_chapStatsSettings.enabled));
				rowColor = MenuToggleStyle(g_chapStatsSettings.enabled);
				break;
			case ChapStatsMenuAction::ToggleScore:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), MenuOnOff(g_chapStatsSettings.score));
				rowColor = MenuToggleStyle(g_chapStatsSettings.score);
				break;
			case ChapStatsMenuAction::CycleLayout: {
				const wchar_t* layLab = UiText(UiId::ChapStatsLayoutCards, L"角色卡");
				switch (g_chapStatsSettings.layout) {
				case 0:
					layLab = UiText(UiId::ChapStatsLayoutTable, L"横表");
					break;
				case 2:
					layLab = UiText(UiId::ChapStatsLayoutTactical, L"战术简报");
					break;
				case 3:
					layLab = UiText(UiId::ChapStatsLayoutGrid, L"档案卡阵列");
					break;
				case 4:
					layLab = UiText(UiId::ChapStatsLayoutArcade, L"街机排行榜");
					break;
				default:
					break;
				}
				swprintf_s(buf, 192, UiText(row.label, row.chinese), layLab);
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			}
			case ChapStatsMenuAction::OpenScoreHud:
				wcsncpy_s(buf, _countof(buf), UiText(row.label, row.chinese), _TRUNCATE);
				break;
			case ChapStatsMenuAction::OpenStyle:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), digit);
				break;
			case ChapStatsMenuAction::OpenSize:
				wcsncpy_s(buf, _countof(buf), UiText(row.label, row.chinese), _TRUNCATE);
				break;
			case ChapStatsMenuAction::OpenDisplay:
				wcsncpy_s(buf, _countof(buf), UiText(row.label, row.chinese), _TRUNCATE);
				break;
			case ChapStatsMenuAction::CyclePageDuration:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), g_chapStatsSettings.pageSec);
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			}
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, rowColor, buf);
			y += lh;
		}
		ui.Footer();

	} else if (g_menuPage == kMenuPageChapStatsSize) {

		swprintf_s(buf, 192, UiText(UiId::ChapStatsSizeTitle, L"章节结算面板 · 大小设置  v%s"), SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		for (int i = MenuRowBegin(kChapStatsSizeMenuItems, g_menuSub);
		    i < MenuRowEnd(kChapStatsSizeMenuItems, g_menuSub); ++i) {
			const int digit = MenuRowDigit(i);
			const auto& row = kChapStatsSizeMenuItems[i];
			MenuRowStyle rowColor = ui.cAdjust;
			switch (row.action) {
			case ChapStatsSizeMenuAction::AdjustScale:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), g_chapStatsSettings.scale);
				rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
				break;
			case ChapStatsSizeMenuAction::ToggleResolutionScale:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), MenuOnOff(g_chapStatsSettings.resScale));
				rowColor = MenuToggleStyle(g_chapStatsSettings.resScale);
				break;
			default:
				buf[0] = L'\0';
				rowColor = ui.cMuted;
				break;
			}
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, rowColor, buf);
			y += lh;
		}
		ui.Footer();

	} else if (g_menuPage == kMenuPageChapStatsDisplay) {

		swprintf_s(buf, 192, UiText(UiId::ChapStatsDisplayTitle, L"章节结算面板 · 显示设置  v%s"),
		    SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		for (int i = MenuRowBegin(kChapStatsDisplayMenuItems, g_menuSub);
		    i < MenuRowEnd(kChapStatsDisplayMenuItems, g_menuSub); ++i) {
			const int digit = MenuRowDigit(i);
			const auto& row = kChapStatsDisplayMenuItems[i];
			bool* setting = nullptr;
			const wchar_t* label = nullptr;
			MenuRowStyle rowColor = ui.cText;
			switch (row.action) {
			case ChapStatsDisplayMenuAction::CycleRows:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), g_chapStatsSettings.maxRows);
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			case ChapStatsDisplayMenuAction::CycleView: {
				const wchar_t* viewLab =
				    g_chapStatsSettings.view == 1
				        ? UiText(UiId::ChapStatsViewSelf, L"仅自己")
				        : (g_chapStatsSettings.view == 2 ? UiText(UiId::ChapStatsViewNone, L"不显示")
				                                         : UiText(UiId::ChapStatsViewAll, L"全部"));
				swprintf_s(buf, 192, UiText(row.label, row.chinese), viewLab);
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
				break;
			}
			case ChapStatsDisplayMenuAction::ToggleOverview:
				setting = &g_chapStatsSettings.overview;
				label = UiText(row.label, row.chinese);
				rowColor = g_chapStatsSettings.score ? MenuToggleStyle(*setting) : ui.cMuted;
				break;
			case ChapStatsDisplayMenuAction::ToggleKills:
				setting = &g_chapStatsSettings.kills;
				label = UiText(row.label, row.chinese);
				rowColor = MenuToggleStyle(*setting);
				break;
			case ChapStatsDisplayMenuAction::ToggleDamage:
				setting = &g_chapStatsSettings.damage;
				label = UiText(row.label, row.chinese);
				rowColor = MenuToggleStyle(*setting);
				break;
			case ChapStatsDisplayMenuAction::ToggleSpecialInfected:
				setting = &g_chapStatsSettings.specialInfected;
				label = UiText(row.label, row.chinese);
				rowColor = MenuToggleStyle(*setting);
				break;
			case ChapStatsDisplayMenuAction::ToggleTeam:
				setting = &g_chapStatsSettings.team;
				label = UiText(row.label, row.chinese);
				rowColor = MenuToggleStyle(*setting);
				break;
			case ChapStatsDisplayMenuAction::ToggleSpecial:
				setting = &g_chapStatsSettings.special;
				label = UiText(row.label, row.chinese);
				rowColor = MenuToggleStyle(*setting);
				break;
			default:
				buf[0] = L'\0';
				rowColor = ui.cMuted;
				break;
			}
			if (setting) swprintf_s(buf, 192, label, MenuOnOff(*setting));
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, rowColor, buf);
			y += lh;
		}
		SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::ChapStatsPagesHint,
		        L"隐藏统计页会移除其评分：击杀页负责普感/Tank/Witch击杀，伤害页按对Tank/Witch造成的伤害计分，特感页负责六种普通特感（含各自爆头分）；团队贡献与特殊页分别计分。总览页只控制显示。"),
		    MenuHintGap());
		ui.Footer();

	} else if (g_menuPage == kMenuPageChapStatsScoreHud) {

		swprintf_s(buf, 192, UiText(UiId::ChapStatsScoreHudSetupTitle, L"评分变化 HUD 设置  v%s"),
		    SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::ChapStatsScoreHudHint,
		        L"逐次显示加减分原因，包括特感种类和击杀附加分；本章总分使用章节评分规则。"),
		    MenuHintGap());
		const bool prereq = g_chapStatsSettings.enabled && g_chapStatsSettings.score;
		const MenuRowStyle toggleColor = prereq ? MenuToggleStyle(g_chapStatsSettings.scoreHud) : ui.cMuted;
		for (int i = MenuRowBegin(kChapStatsScoreHudMenuItems, g_menuSub);
		    i < MenuRowEnd(kChapStatsScoreHudMenuItems, g_menuSub); ++i) {
			const int digit = MenuRowDigit(i);
			const auto& row = kChapStatsScoreHudMenuItems[i];
			MenuRowStyle rowColor = ui.cText;
			switch (row.action) {
			case ChapStatsScoreHudMenuAction::ToggleEnabled:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), MenuOnOff(g_chapStatsSettings.scoreHud));
				rowColor = toggleColor;
				break;
			case ChapStatsScoreHudMenuAction::AdjustScale:
				swprintf_s(buf, 192, UiText(row.label, row.chinese), g_chapStatsSettings.scoreHudScale);
				rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
				break;
			case ChapStatsScoreHudMenuAction::ResetPosition:
				ui.Line(y, RGB(180, 220, 255),
				    UiText(UiId::ChapStatsScoreHudMoveHint,
				        L"    方向键移动位置（按住连移，Shift 大步）。打开本页时显示位置预览。"));
				y += lh;
				wcsncpy_s(buf, _countof(buf), UiText(row.label, row.chinese), _TRUNCATE);
				break;
			default:
				buf[0] = L'\0';
				rowColor = ui.cMuted;
				break;
			}
			MenuRenumberItem(buf, _countof(buf), digit);
			ui.Line(y, rowColor, buf);
			y += lh;
			if (row.action == ChapStatsScoreHudMenuAction::ToggleEnabled && !prereq)
				y = SurfWrapDesign(y, RGB(255, 80, 80),
				    UiText(UiId::ChapStatsScoreHudPrereqHint,
				        L"    先开启章节结算面板 HUD 和评分系统；在此之前，本 HUD 不采集也不显示分数变化。"),
				    MenuHintGap());
		}
		ui.Footer();

	} else if (g_menuPage == kMenuPageTabBoardStyle || g_menuPage == kMenuPageChapStatsStyle) {

		// Shared style page body (TAB board / chapter stats); the panel previews
		// with the edited style in the screen center while in game.
		const bool tab = g_menuPage == kMenuPageTabBoardStyle;
		const PanelStyle& st = tab ? TabBoardDisplay().style : g_chapStatsSettings.style;
		swprintf_s(buf, 192,
		    tab ? UiText(UiId::PanelStyleTitleTab, L"TAB 计分面板 - 面板样式  v%s")
		        : UiText(UiId::PanelStyleTitleChap, L"章节结算面板 - 面板样式  v%s"),
		    SKEETO_VERSION_W);
		ui.Line(10, ui.cTitle, buf);
		ui.Rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::PanelStyleHint, L"改动立即保存。在游戏中打开本页时，屏幕中央用实时数据预览面板。"),
		    MenuHintGap());
		y += 4;
		const bool classic = st.theme == PanelTheme::Classic;
		const auto byTheme = UiText(UiId::PsByTheme, L"随主题");
		for (int i = 0; i < (int)_countof(kPanelStyleMenuItems); ++i) {
			const auto& row = kPanelStyleMenuItems[i];
			MenuRowStyle rowColor = ui.cText;
			switch (row.action) {
			case PanelStyleMenuAction::Theme:
				swprintf_s(buf, 192, UiText(UiId::PanelStyleThemeRow, L"[1] 视觉主题 【%s】"),
				    PanelThemeName(st.theme));
				break;
			case PanelStyleMenuAction::Motion:
				swprintf_s(buf, 192, UiText(UiId::PanelStyleMotionRow, L"[2] 主题动效 %s"),
				    classic ? UiText(UiId::PsStill, L"【经典为静态】") : MenuOnOff(st.motion));
				rowColor = MenuToggleStyle(st.motion);
				break;
			case PanelStyleMenuAction::Alpha:
				swprintf_s(buf, 192, UiText(UiId::PanelStyleAlphaRow, L"[3] 背景不透明度 【%d%%】"), st.alpha);
				break;
			case PanelStyleMenuAction::Border:
				swprintf_s(buf, 192, UiText(UiId::PanelStyleBorderRow, L"[4] 边框 【%s】"),
				    PanelStyleBorderName(st.border));
				break;
			case PanelStyleMenuAction::Zebra:
				swprintf_s(buf, 192, UiText(UiId::PanelStyleZebraRow, L"[5] 行斑马纹 %s"), MenuOnOff(st.zebra));
				rowColor = MenuToggleStyle(st.zebra);
				break;
			case PanelStyleMenuAction::Background:
				swprintf_s(buf, 192, UiText(UiId::PanelStyleBgRow, L"[6] 背景颜色 【%s】"),
				    classic ? PanelStyleBgName(st.bg) : byTheme);
				break;
			case PanelStyleMenuAction::Accent:
				swprintf_s(buf, 192, UiText(UiId::PanelStyleAccentRow, L"[7] 强调 / 高亮色 【%s】"),
				    classic ? PanelStyleAccentName(st.accent) : byTheme);
				break;
			case PanelStyleMenuAction::Text:
				swprintf_s(buf, 192, UiText(UiId::PanelStyleTextRow, L"[8] 文字颜色 【%s】"),
				    classic ? PanelStyleTextName(st.text) : byTheme);
				break;
			case PanelStyleMenuAction::Reset:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::PanelStyleReset, L"[9] 恢复默认样式"), _TRUNCATE);
				break;
			default:
				continue;
			}
			MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
			if (!PanelStyleRowEnabled(row.action, st.theme))
				rowColor = ui.cMuted;
			else if (row.choice)
				rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			ui.Line(y, rowColor, buf);
			y += lh;
		}
		if (classic) {
			wchar_t hint[320]{};
			swprintf_s(hint, 320,
			    UiText(UiId::PanelStyleCustomHint,
			        L"    经典主题可自选配色。在控制台输入 %hs R G B 设置自定义底色（每项 0–255，当前 %d %d %d）。"),
			    tab ? "skeeto_tab_board_bg_rgb" : "skeeto_chapter_stats_bg_rgb", st.cr, st.cg, st.cb);
			y = SurfWrapDesign(y, ui.cHint, hint, MenuHintGap());
		} else {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::PsThemeHint, L"    关闭动效会保留插画。切回经典主题即可恢复和调整原来的配色。"),
			    MenuHintGap());
		}
		ui.Footer();
	}
}
