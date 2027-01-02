#include "menu/pages/skeeto_custom_hud_hub_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "tab/skeeto_tab_input.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/skeeto_ui_reload.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/satellite/skeeto_hud.h"
#include "settings/skeeto_chapstats_settings.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "settings/skeeto_hud_visibility.h"
#include "hud/shared/skeeto_hud_layout.h"

bool CustomHudHubMenuKey(int digit) {
	const auto page = HudSuiteLookup(g_menuPage);
	if (page.count) {
		if (digit == 0) {
			MenuNavigate(page.parent);
			EngClientCmd("play buttons/button11");
		} else if (digit > 0 && digit <= kMenuItemsPerPage) {
			const int index = g_menuSub * kMenuItemsPerPage + digit - 1;
			if (index < 0 || index >= page.count) return true;
			const auto item = page.row(index);
			if (item.targetPage >= 0) MenuNavigate(item.targetPage);
			else {
				if (item.part == kHudSuiteSiCount)
					HudSuiteSiCountFlag(page.suite) = !HudSuiteSiCountFlag(page.suite);
				else if (item.part == kHudSuiteMission)
					HudSuiteMissionFlag(page.suite) = !HudSuiteMissionFlag(page.suite);
				else if (item.part < 0)
					g_hudSuite = g_hudSuite == page.suite ? HudSuite::Off : page.suite;
				else
					HudSuiteMask(page.suite) ^= 1 << item.part;
				SaveSettings();
			}
			EngClientCmd("play buttons/button14");
		}
		return true;
	}
	if (g_menuPage == kMenuPageHudSteamAvatars) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCustomHudHub);
			EngClientCmd("play buttons/button11");
		} else if (const auto* row = MenuRowAt(kHudSteamAvatarMenuItems, g_menuSub, digit)) {
			*row->enabled = !*row->enabled;
			SaveSettings();
			EngClientCmd("play buttons/button14");
		}
		return true;
	}
	if (g_menuPage != kMenuPageCustomHudHub) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (digit < 1 || digit > kCustomHudMenuItemsPerPage) return false;
	const int displayIndex = g_menuSub * kCustomHudMenuItemsPerPage + (digit - 1);
	if (displayIndex < 0 || displayIndex >= CustomHudMenuItemCount()) return false;
	const CustomHudMenuItem& item = kCustomHudMenu[displayIndex];
	switch (item.action) {
	case CustomHudMenuAction::ReloadUi:
		SktUiRequestReload();
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::ReloadVideoMode:
		SktUiRequestVideoReload();
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::ToggleHideAllCustomHud:
		g_optHideAllCustomHud = !g_optHideAllCustomHud;
		SaveSettings();
		Log("menu: hideAllCustomHud=%d", g_optHideAllCustomHud ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::TogglePauseSampling:
		g_optPauseSampling = !g_optPauseSampling;
		SaveSettings();
		Log("menu: pauseSampling=%d", g_optPauseSampling ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::AdjustNudgeStep:
		return MenuSelectChoice(digit);
	case CustomHudMenuAction::ToggleHudResolutionScale:
		g_optHudResolutionScale = !g_optHudResolutionScale;
		HudRefreshResolutionScale();
		SaveSettings();
		Log("menu: hudResolutionScale=%d pct=%d", g_optHudResolutionScale ? 1 : 0, g_hudResolutionScalePct);
		EngClientCmd("play buttons/button14");
		return true;
	case CustomHudMenuAction::OpenSettings:
	case CustomHudMenuAction::OpenTabBoard:
	case CustomHudMenuAction::OpenChapterStats:
		MenuNavigate(item.targetPage);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return false;
	}
}

void CustomHudHubMenuAdjust(int dir) {
	const int digit = MenuChoiceDigit();
	const int index = g_menuSub * kCustomHudMenuItemsPerPage + digit - 1;
	if (!digit || index < 0 || index >= CustomHudMenuItemCount()
		|| kCustomHudMenu[index].action != CustomHudMenuAction::AdjustNudgeStep) return;
	const int step = ClampAdd(g_hudNudgeStep, dir, 1, kHudNudgeMax);
	if (step != g_hudNudgeStep) {
		g_hudNudgeStep = step;
		SaveSettings();
	}
}

void HudSuiteMenuPaint(MenuPagePaint& ui) {
	const auto page = HudSuiteLookup(g_menuPage);
	const int pages = MenuRowPagesFor(page.count);
	const wchar_t* heading = UiText(page.title.id, page.title.chinese);
	wchar_t titleBuf[96]{};
	if (pages > 1) swprintf_s(titleBuf, L"%s (%d/%d)", heading, g_menuSub + 1, pages);
	ui.Line(10, ui.cTitle, pages > 1 ? titleBuf : heading);
	ui.Rule();
	int y = 48;
	const int start = g_menuSub * kMenuItemsPerPage;
	const int end = (start + kMenuItemsPerPage < page.count) ? start + kMenuItemsPerPage : page.count;
	for (int i = start; i < end; ++i) {
		const auto item = page.row(i);
		wchar_t buf[128]{};
		const auto name = UiText(item.id, item.text);
		const int digit = MenuRowDigit(i);
		if (item.targetPage >= 0) {
			swprintf_s(buf, UiText(UiId::MenuEnterSettingsFmt, L"[%d] %s 【进入设置】"), digit, name);
			ui.Line(y, ui.cText, buf);
		} else {
			const bool active = item.part == kHudSuiteSiCount   ? HudSuiteSiCountFlag(page.suite)
			                    : item.part == kHudSuiteMission ? HudSuiteMissionFlag(page.suite)
			                    : item.part < 0 ? page.suite == g_hudSuite
			                                    : (HudSuiteMask(page.suite) & (1 << item.part)) != 0;
			swprintf_s(buf, L"[%d] %s %s", digit, name, MenuOnOff(active));
			ui.Line(y, MenuToggleStyle(active), buf);
		}
		y += MenuDesignLineH();
	}
	if (page.description.chinese)
		SurfWrapDesign(y, ui.cMuted, UiText(page.description.id, page.description.chinese), MenuHintGap());
	if (page.items == kHudSuiteParts && g_menuSub == 0)
		SurfWrapDesign(y, ui.cMuted,
		    UiText(UiId::HudSuitePartsHint, L"    右上角击杀列表和底部个人击杀广播可分别开关。"), MenuHintGap());
	ui.Footer();
}

void CustomHudHubMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageCustomHudHub) return;
	wchar_t buf[192]{};

	const int subN = MenuPageSubCount(kMenuPageCustomHudHub);
	swprintf_s(buf, 192, UiText(UiId::Text_11a743ec, L"战斗信息可视化 · %s (%d/%d)"), kHudGroupTitles[g_menuSub],
	    g_menuSub + 1, subN);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = SurfWrapDesign(48, ui.cHint,
	    UiText(UiId::Text_5e73194c, L"设置时可预览 HUD，关闭菜单后以开关状态为准。"), 10);

	const int kCount = CustomHudMenuItemCount();
	const int perSub = kCustomHudMenuItemsPerPage;
	const int start = g_menuSub * perSub;
	const int end = (start + perSub < kCount) ? (start + perSub) : kCount;
	for (int i = start; i < end; ++i) {
		const CustomHudMenuItem& item = kCustomHudMenu[i];
		const wchar_t* name = UiText(item.nameId, item.name);
		const wchar_t* desc = UiText(item.descId, item.desc);
		switch (item.action) {
		case CustomHudMenuAction::ReloadUi: {
			const bool reloaded = SktUiReloadNoticeActive();
			if (reloaded)
				swprintf_s(buf, 192, UiText(UiId::SktUiReloadRow, L"[%d] %s  【已重载】"), i - start + 1, name);
			else
				swprintf_s(buf, 192, L"[%d] %s", i - start + 1, name);
			ui.Line(y, reloaded ? RGB(120, 220, 140) : ui.cText, buf);
			break;
		}
		case CustomHudMenuAction::ReloadVideoMode:
			swprintf_s(buf, 192, L"[%d] %s", i - start + 1, name);
			ui.Line(y, ui.cText, buf);
			break;
		case CustomHudMenuAction::ToggleHideAllCustomHud:
			swprintf_s(buf, 192, L"[%d] %s %s", i - start + 1, name, MenuOnOff(g_optHideAllCustomHud));
			ui.Line(y, MenuToggleStyle(g_optHideAllCustomHud), buf);
			break;
		case CustomHudMenuAction::TogglePauseSampling:
			swprintf_s(buf, 192, L"[%d] %s %s", i - start + 1, name, MenuOnOff(g_optPauseSampling));
			ui.Line(y, MenuToggleStyle(g_optPauseSampling), buf);
			break;
		case CustomHudMenuAction::ToggleHudResolutionScale:
			swprintf_s(buf, 192, L"[%d] %s %s 【%d%%】", i - start + 1, name, MenuOnOff(g_optHudResolutionScale),
			    g_optHudResolutionScale ? g_hudResolutionScalePct : 100);
			ui.Line(y, MenuToggleStyle(g_optHudResolutionScale), buf);
			break;
		case CustomHudMenuAction::AdjustNudgeStep:
			swprintf_s(buf, L"[%d] %s 【%d px】", i - start + 1, name, g_hudNudgeStep);
			ui.Line(y, MenuChoiceLabel(buf, _countof(buf), i - start + 1, ui.cAdjust), buf);
			break;
		case CustomHudMenuAction::OpenTabBoard:
			swprintf_s(buf, 192, UiText(UiId::TabBoardEntryFmt, L"[%d] %s 【进入设置】 %s"), i - start + 1, name,
			    MenuOnOff(TabBoardEnabled()));
			ui.Line(y, ui.cText, buf);
			break;
		case CustomHudMenuAction::OpenChapterStats:
			swprintf_s(buf, 192, UiText(UiId::TabBoardEntryFmt, L"[%d] %s 【进入设置】 %s"), i - start + 1, name,
			    MenuOnOff(g_chapStatsSettings.enabled));
			ui.Line(y, ui.cText, buf);
			break;
		case CustomHudMenuAction::OpenSettings:
			swprintf_s(buf, 192, UiText(UiId::MenuEnterSettingsFmt, L"[%d] %s 【进入设置】"), i - start + 1, name);
			ui.Line(y, ui.cText, buf);
			break;
		default:
			buf[0] = L'\0';
			break;
		}
		y += MenuDesignLineH();
		y = SurfWrapDesign(y, ui.cMuted, desc, MenuHintGap());
	}
	ui.PageNav(subN);
	ui.Footer();
}

void HudSteamAvatarMenuPaint(MenuPagePaint& ui) {
	ui.Line(10, ui.cTitle, UiText(UiId::HudSteamAvatarsName, L"HUD 优先显示 Steam 头像"));
	ui.Rule();
	int y = 48;
	for (int i = MenuRowBegin(kHudSteamAvatarMenuItems, g_menuSub);
	    i < MenuRowEnd(kHudSteamAvatarMenuItems, g_menuSub); ++i) {
		const auto& item = kHudSteamAvatarMenuItems[i];
		wchar_t buf[192]{};
		swprintf_s(buf, _countof(buf), UiText(item.id, item.text), MenuOnOff(*item.enabled));
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, MenuToggleStyle(*item.enabled), buf);
		y += MenuDesignLineH();
	}
	SurfWrapDesign(y, ui.cMuted,
	    UiText(UiId::HudSteamAvatarsFallback, L"    机器人或 Steam 头像未加载时仍显示角色头像。"), MenuHintGap());
	ui.Footer();
}
