#include "menu/pages/skeeto_navigation_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "skeeto_version.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_feature_gate.h"
#include "hud/world/skeeto_route_progress_hud.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/pages/skeeto_interact_scan_menu.h"

int g_navMenuSel = -1;

static void NavMenuSetAndSave(int index, int value) {
	skeeto_nav::Set(index, value);
	RequestDeferredSettingsSave(GetTickCount() + 400u);
}

void NavMenuAdjust(int direction) {
	if (!NavMenuHasSettingSelection()) return;
	const int index = g_navMenuSel;
	if (index <= 0 || index >= skeeto_nav::kSettingCount) return;
	int value = skeeto_nav::Get(index);
	if (skeeto_nav::Maximum(index) == 1)
		value = value ? 0 : 1;
	else if (index == 9)
		value = (value + direction + (int)skeeto_nav::GoalCount() + 1) % ((int)skeeto_nav::GoalCount() + 1);
	else if (index == kNavStyleSetting)
		value = (value + direction + 4) % 4;
	else if (index == kNavArrowColorSetting)
		value = (value + direction + 7) % 7;
	else
		value = ClampAdd(value, direction * NavMenuStep(index), skeeto_nav::Minimum(index), skeeto_nav::Maximum(index));
	NavMenuSetAndSave(index, value);
}

bool NavigationMenuKey(int digit) {
	if (!(g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay
		|| g_menuPage == kMenuPageNavRoute || g_menuPage == kMenuPageNavSupplies
		|| g_menuPage == kMenuPageNavWeapons)) return false;
	const bool categoryRoot = g_menuPage == kMenuPageNavigation;
	if (digit == 0) {
		MenuNavigate(categoryRoot ? kMenuPageRoot : kMenuPageNavigation);
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (categoryRoot) {
		if (digit >= 1 && digit <= NavCategoryItemCount()) {
			MenuNavigate(kNavCategoryItems[digit - 1].targetPage);
			EngClientCmd("play buttons/button14");
			return true;
		}
		return false;
	}
	const int row = digit - 1;
	const int index = NavMenuSettingIndexForRow(g_menuPage, g_menuSub, row);
	if (index >= 0) {
		if (index == 0) {
			// The minimap master is a direct action, not an adjustable row.
			g_navMenuSel = -1;
			NavMenuSetAndSave(0, skeeto_nav::Enabled() ? 0 : 1);
		} else {
			if (NavMenuAdjustable(index)) {
				g_navMenuSel = g_navMenuSel == index ? -1 : index;
			} else {
				g_navMenuSel = -1;
				NavMenuSetAndSave(index, skeeto_nav::Get(index) ? 0 : 1);
			}
		}
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (index == kNavRowEditMap && skeeto_nav::Enabled()) {
		g_navMenuSel = -1;
		MenuToggle();
		skeeto_nav::BeginEdit();
		return true;
	}
	if (index == kNavRowReload && skeeto_nav::Active()) {
		g_navMenuSel = -1;
		skeeto_nav::Reload();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (index == kNavRowWorldEdit
		&& skeeto_nav::Get(8) && skeeto_nav::Get(44) && skeeto_nav::Get(kNavWorldHudSetting)) {
		g_navMenuSel = -1;
		MenuToggle();
		skeeto_nav::BeginWorldHudEdit();
		return true;
	}
	return false;
}

bool RouteProgressHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageRouteProgressHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageSkeetoScript);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const RouteProgressHudMenuItem* item = MenuRowAt(kRouteProgressHudMenuItems, g_menuSub, digit);
	if (!item) return true;
	bool persist = true;
	switch (item->action) {
	case RouteProgressHudMenuAction::Toggle:
		g_optRouteProgressHud = !g_optRouteProgressHud;
		skeeto_nav::SetProgressEnabled(g_optRouteProgressHud && SkeetoFeaturesOn());
		break;
	case RouteProgressHudMenuAction::ResetPosition:
		g_routeProgressAbs = false;
		g_routeProgressX = 0;
		g_routeProgressY = 120;
		break;
	case RouteProgressHudMenuAction::Diagnostic: {
		char diagnostic[512]{};
		skeeto_nav::ProgressStats(diagnostic, sizeof diagnostic);
		ConEcho(diagnostic);
		persist = false;
		break;
	}
	case RouteProgressHudMenuAction::ToggleSound:
		g_routeProgressSound = !g_routeProgressSound;
		break;
	case RouteProgressHudMenuAction::CycleMode:
		return MenuSelectChoice(digit);
	default:
		return true;
	}
	if (persist) SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool RouteProgressHudMenuAdjust(int) {
	const auto* item = MenuRowAt(kRouteProgressHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item || item->action != RouteProgressHudMenuAction::CycleMode) return false;
	g_routeProgressMode = g_routeProgressMode == 1 ? 0 : 1;
	SaveSettings();
	return true;
}

void NavigationMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageNavigation && g_menuPage != kMenuPageNavDisplay && g_menuPage != kMenuPageNavRoute &&
	    g_menuPage != kMenuPageNavSupplies && g_menuPage != kMenuPageNavWeapons)
		return;
	wchar_t buf[192]{};

	const int rh = MenuDesignLineH() + 6;
	const bool categoryRoot = g_menuPage == kMenuPageNavigation;
	const int subN = MenuPageSubCount(g_menuPage);
	const int rows = categoryRoot ? 5 : NavMenuPageRows(g_menuPage, g_menuSub);
	const wchar_t* pageTitle = UiText(UiId::NavTitle, L"小地图导航与物资提示");
	if (g_menuPage == kMenuPageNavDisplay)
		pageTitle = UiText(UiId::NavDisplayTitle, L"小地图显示与布局");
	else if (g_menuPage == kMenuPageNavRoute)
		pageTitle = UiText(UiId::NavRouteTitle, L"路线导航与安全屋");
	else if (g_menuPage == kMenuPageNavSupplies) {
		swprintf_s(buf, 192, UiText(UiId::NavSuppliesTitle, L"物资筛选（%d/%d）"), g_menuSub + 1, subN);
		pageTitle = buf;
	} else if (g_menuPage == kMenuPageNavWeapons) {
		swprintf_s(buf, 192, UiText(UiId::NavWeaponsTitle, L"具体枪械筛选（%d/%d）"), g_menuSub + 1, subN);
		pageTitle = buf;
	}
	ui.Line(10, ui.cTitle, pageTitle);
	ui.Rule();
	if (categoryRoot) {
		ui.Line(52, RGB(255, 220, 80),
		    UiText(UiId::NavSourceCredit, L"源代码提供者：Ragdoll，已获得授权。Skeeto仅负责整合与一些优化。"));
		for (int i = 0; i < NavCategoryItemCount(); ++i) {
			const NavCategoryItem& item = kNavCategoryItems[i];
			wchar_t text[192]{};
			wcsncpy_s(text, _countof(text), UiText(item.labelId, item.fallback), _TRUNCATE);
			MenuRenumberItem(text, _countof(text), i + 1);
			ui.Line(52 + (i + 1) * rh, ui.cText, text);
		}
	} else {
		for (int row = 0; row < rows; ++row) {
			const int index = NavMenuSettingIndexForRow(g_menuPage, g_menuSub, row);
			if (index >= 0) {
				const int value = skeeto_nav::Get(index);
				const wchar_t* name = UiText(kNavUiLabels[index].id, kNavUiLabels[index].chinese);
				if (index == kNavArrowColorSetting)
					swprintf_s(buf, 192, UiText(UiId::NavArrowColorRow, L"[%d] %s [%s]"), row + 1, name,
					    NavArrowColorName(value));
				else if (index == kNavShapeSetting)
					swprintf_s(buf, 192, L"[%d] %s [%s]", row + 1, name,
					    UiText(value ? UiId::NavMapShapeSquare : UiId::NavMapShapeDisc, value ? L"方形" : L"圆盘"));
				else if (index == kNavStyleSetting)
					swprintf_s(buf, 192, L"[%d] %s [%s]", row + 1, name,
					    value == 3   ? UiText(UiId::NavMapStyleBloom, L"星霓")
					    : value == 2 ? UiText(UiId::NavMapStyleSurvey, L"测绘手稿")
					                 : UiText(value ? UiId::NavMapStyleTactical : UiId::NavMapStyleClassic,
					                       value ? L"战术夜视" : L"经典"));
				else if (index == kNavItemStyleSetting)
					swprintf_s(buf, 192, L"[%d] %s [%s]", row + 1, name,
					    UiText(value ? UiId::NavItemStyleText : UiId::NavItemStyleIcon, value ? L"文字" : L"图标"));
				else if (skeeto_nav::Maximum(index) == 1)
					swprintf_s(buf, 192, L"[%d] %s %s", row + 1, name, MenuOnOff(value != 0));
				else if (index == 9 && value == 0)
					swprintf_s(buf, 192, UiText(UiId::NavAdjustAutoRow, L"[%d] %s [%s]"), row + 1, name,
					    UiText(UiId::LanguageAuto, L"自动"));
				else
					swprintf_s(buf, 192, UiText(UiId::NavRefreshRow, L"[%d] %s [%d]"), row + 1, name, value);
				const auto color = NavMenuAdjustable(index)
				                       ? MenuAdjustLabel(buf, _countof(buf), g_navMenuSel == index, ui.cAdjust)
				                       : MenuToggleStyle(value != 0);
				ui.Line(52 + row * rh, color, buf);
			} else if (index == kNavRowEditMap) {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::NavEdit, L"[4] 编辑小地图位置"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), row + 1);
				ui.Line(52 + row * rh, skeeto_nav::Enabled() ? ui.cText : ui.cMuted, buf);
			} else if (index == kNavRowReload) {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::NavReload, L"[4] 重新读取 NAV"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), row + 1);
				ui.Line(52 + row * rh, skeeto_nav::Active() ? ui.cText : ui.cMuted, buf);
			} else if (index == kNavRowWorldEdit) {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::NavWorldEdit, L"[7] 调整路线提示 HUD 位置"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), row + 1);
				ui.Line(52 + row * rh,
				    skeeto_nav::Get(8) && skeeto_nav::Get(44) && skeeto_nav::Get(kNavWorldHudSetting) ? ui.cText
				                                                                                      : ui.cMuted,
				    buf);
			}
		}
	}
	const int statusY = 52 + rows * rh + 10;
	swprintf_s(buf, 192, L"%s: %s", UiText(UiId::NavStatus, L"状态"), skeeto_nav::Status());
	ui.Line(statusY, ui.cHint, buf);
	if (categoryRoot) {
		SurfWrapDesign(statusY + rh, ui.cMuted,
		    UiText(UiId::NavRootHint,
		        L"小地图开关：skeeto_nav [0|1]。单独显示世界路线时，同时开启“路线导航”和“世界路线提示”即可；切换安全屋：skeeto_nav_goal（无参数循环，auto 恢复自动）"));
	} else if (NavMenuHasSettingSelection()) {
		const wchar_t* selected = UiText(kNavUiLabels[g_navMenuSel].id, kNavUiLabels[g_navMenuSel].chinese);
		if (subN > 1)
			swprintf_s(buf, 192, UiText(UiId::NavAdjustPageHint, L"[-/+] 调整：%s    ←/→ 切换子页"), selected);
		else if (g_menuPage == kMenuPageNavDisplay)
			swprintf_s(buf, 192, UiText(UiId::NavDisplayHint, L"[-/+] 调整：%s    下一页编辑小地图位置"), selected);
		else
			swprintf_s(buf, 192, UiText(UiId::NavAdjustHint, L"[-/+] 调整：%s"), selected);
		ui.Line(statusY + rh, ui.cMuted, buf);
	} else {
		ui.Line(statusY + rh, ui.cMuted, UiText(UiId::NavPageHint, L"选择一项进入或执行操作"));
	}
	if (g_menuPage == kMenuPageNavDisplay)
		ui.Line(statusY + 2 * rh, ui.cHint,
		    UiText(UiId::NavRefreshHint,
		        L"默认 10 FPS，最高 120；控制小地图与世界路线提示的刷新，数值越高处理开销越大。"));
	ui.Footer();
	ui.PageNav(subN);
}

void RouteProgressHudMenuPaint(MenuPagePaint& ui) {
	if (!(g_menuPage == kMenuPageRouteProgressHud)) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::ProgressMenuTitle, L"战役完成度显示  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kRouteProgressHudMenuItems, g_menuSub);
	    i < MenuRowEnd(kRouteProgressHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kRouteProgressHudMenuItems[i].action) {
		case RouteProgressHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::ProgressMenuToggle, L"[1] 战役完成度显示 %s"),
			    MenuOnOff(g_optRouteProgressHud));
			rowColor = MenuToggleStyle(g_optRouteProgressHud);
			break;
		case RouteProgressHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::ProgressResetPosition, L"[2] 复位位置"), _TRUNCATE);
			break;
		case RouteProgressHudMenuAction::Diagnostic:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::ProgressDiagnostic, L"[3] 输出进度诊断到控制台"), _TRUNCATE);
			break;
		case RouteProgressHudMenuAction::ToggleSound:
			swprintf_s(buf, 192, UiText(UiId::ProgressSound, L"[5] 阶段提示音 %s"),
			    MenuOnOff(g_routeProgressSound));
			rowColor = MenuToggleStyle(g_routeProgressSound);
			break;
		case RouteProgressHudMenuAction::CycleMode:
			swprintf_s(buf, 192, UiText(UiId::ProgressDisplayMode, L"[4] 显示模式 [%s]"),
			    g_routeProgressMode == 1 ? UiText(UiId::ProgressModeLive, L"实时常驻")
			                             : UiText(UiId::ProgressModeThreshold, L"阶段提示"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
		if (kRouteProgressHudMenuItems[i].action == RouteProgressHudMenuAction::Toggle) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::ProgressMenuHint,
			        L"    25 / 50 / 75 / 90% 每轮各提示一次，阶段提示显示 5 秒。按参考路线估算个人路程，中途开启从当时的位置起算，终章抵达目标区即算完成路程。"),
			    MenuHintGap());
			ui.Line(y, ui.cHint,
			    UiText(UiId::ProgressMoveHint, L"    方向键调整位置，Shift 大步；当前显示 50% 演示提示。"));
			y += lh;
		}
	}
	ui.Line(y, ui.cMuted, skeeto_nav::ProgressStatus());
	ui.Footer();
}
