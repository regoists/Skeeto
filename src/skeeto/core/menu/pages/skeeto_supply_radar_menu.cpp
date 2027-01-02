#include "menu/pages/skeeto_supply_radar_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "menu/shell/skeeto_menu_page.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/radar.generated.h"
#include "navigation/skeeto_navigation.h"
#include "menu/shell/skeeto_radar_input.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_pages.h"

static const UiTextEntry kRadarUiLabels[] = {
	{UiId::RadarLabel0, L"物资雷达"}, {UiId::RadarLabel1, L"探测范围（米）"},
	{UiId::RadarLabel2, L"显示数量"}, {UiId::RadarLabel3, L"整体大小（%）"},
	{UiId::RadarLabel4, L"整体透明度（%）"}, {UiId::RadarLabel5, L"显示方向箭头"},
	{UiId::RadarLabel6, L"显示高度差"}, {UiId::RadarLabel7, L"旁观时显示"},
	{UiId::RadarLabel8, L"兼容特殊地图物资"}, {UiId::RadarLabel9, L"数字字体（0原版 1爱心 2猫耳）"},
	{UiId::RadarLabel10, L"武器行数上限"}, {UiId::RadarLabel11, L"武器列数"},
	{UiId::RadarLabel12, L"医疗分类"}, {UiId::RadarLabel13, L"投掷分类"},
	{UiId::RadarLabel14, L"武器分类"}, {UiId::RadarLabel15, L"图标透明度（%）"}
};
static_assert(sizeof(kRadarUiLabels) / sizeof(kRadarUiLabels[0]) == skeeto_nav::kRadarItemBase, "radar label table");
static int g_radarMenuSel = 0;
static bool RadarMenuPage(int page) {
	return page == kMenuPageSupplyRadar || page == kMenuPageSupplyRadarItems
		|| page == kMenuPageSupplyRadarLayout;
}
int RadarMenuItemCount(bool enabledOnly) {
	if (!enabledOnly) return skeeto_nav::kRadarLabelCount - 1; // Labels 1..Count-1; unsupported entries remain visibly disabled.
	int count = 0;
	for (unsigned label = 1; label < (unsigned)skeeto_nav::kRadarLabelCount; ++label) if (skeeto_nav::RadarItemEnabled(label)) ++count;
	return count;
}
static int RadarMenuItemLabel(int sub, int row, bool enabledOnly) {
	if (row < 0 || row >= kMenuItemsPerPage) return -1;
	int slot = sub * kMenuItemsPerPage + row;
	for (unsigned label = 1; label < (unsigned)skeeto_nav::kRadarLabelCount; ++label) {
		if (enabledOnly && !skeeto_nav::RadarItemEnabled(label)) continue;
		if (slot-- == 0) return (int)label;
	}
	return -1;
}

enum class RadarMenuAction : unsigned char {
	None,
	OpenItemFilter,
	OpenLayout,
	ResetLayout,
	ResetAll,
	PrintStatus,
};
struct RadarMainMenuItem {
	int settingIndex;
	RadarMenuAction action;
	UiToken id;
	const wchar_t* text;
};
// Upstream-style 雷达 / 物品 / 界面 grouping, Skeeto numbered pages (max 9).
// No glow page. "调整图标位置" sits next to the master switch.
static constexpr RadarMainMenuItem kRadarMainMenuItems[] = {
	{0, RadarMenuAction::None},
	{-1, RadarMenuAction::OpenLayout, UiId::RadarLayoutEntry, L"[2] 调整图标位置 【进入设置】"},
	{1, RadarMenuAction::None},
	{2, RadarMenuAction::None},
	{6, RadarMenuAction::None},
	{5, RadarMenuAction::None},
	{7, RadarMenuAction::None},
	{8, RadarMenuAction::None},
	{-1, RadarMenuAction::OpenItemFilter, UiId::RadarFilterEntry, L"[9] 物品 【进入设置】"},
	{3, RadarMenuAction::None},
	{4, RadarMenuAction::None},
	{15, RadarMenuAction::None},
	{9, RadarMenuAction::None},
	{10, RadarMenuAction::None},
	{11, RadarMenuAction::None},
	{12, RadarMenuAction::None},
	{13, RadarMenuAction::None},
	{14, RadarMenuAction::None},
	{-1, RadarMenuAction::ResetLayout, UiId::RadarResetLayout, L"[1] 恢复默认布局"},
	{-1, RadarMenuAction::ResetAll, UiId::RadarResetSettings, L"[2] 恢复全部默认设置（关闭雷达）"},
	{-1, RadarMenuAction::PrintStatus, UiId::RadarStatusAction, L"[3] 输出状态到控制台"},
};
static constexpr int RadarMainMenuItemCount() {
	return static_cast<int>(sizeof(kRadarMainMenuItems) / sizeof(kRadarMainMenuItems[0]));
}
int RadarMainMenuPageCount() {
	return MenuPageCountForItems(RadarMainMenuItemCount());
}
static constexpr bool RadarMainMenuItemsValid() {
	bool seen[skeeto_nav::kRadarItemBase + static_cast<int>(RadarMenuAction::PrintStatus)]{};
	if (RadarMainMenuItemCount() != static_cast<int>(sizeof(seen) / sizeof(seen[0]))) return false;
	for (const auto& row : kRadarMainMenuItems) {
		const bool setting = row.action == RadarMenuAction::None;
		if (setting ? (row.settingIndex < 0 || row.settingIndex >= skeeto_nav::kRadarItemBase)
		            : row.settingIndex != -1) return false;
		if (setting != (row.text == nullptr)) return false;
		const int id = setting ? row.settingIndex : skeeto_nav::kRadarItemBase + static_cast<int>(row.action) - 1;
		if (seen[id]) return false;
		seen[id] = true;
	}
	return true;
}
static_assert(RadarMainMenuItemsValid(), "radar settings and actions must occur exactly once");
static const RadarMainMenuItem* RadarMainMenuItemAt(int subpage, int row) {
	if (subpage < 0 || row < 0 || row >= kMenuItemsPerPage) return nullptr;
	const int index = subpage * kMenuItemsPerPage + row;
	return index < RadarMainMenuItemCount() ? &kRadarMainMenuItems[index] : nullptr;
}
static int RadarMainMenuPageRows(int subpage) {
	if (subpage < 0 || subpage >= RadarMainMenuPageCount()) return 0;
	const int remaining = RadarMainMenuItemCount() - subpage * kMenuItemsPerPage;
	return remaining < kMenuItemsPerPage ? remaining : kMenuItemsPerPage;
}
static int RadarMenuSettingIndex(int page, int sub, int row) {
	if (row < 0 || row >= kMenuItemsPerPage) return -1;
	if (page == kMenuPageSupplyRadar) {
		const RadarMainMenuItem* item = RadarMainMenuItemAt(sub, row);
		return item ? item->settingIndex : -1;
	}
	if (page == kMenuPageSupplyRadarItems) {
		const int label = RadarMenuItemLabel(sub, row, false);
		return label > 0 && skeeto_nav::RadarItemSupported((unsigned)label) ? skeeto_nav::kRadarItemBase + label : -1;
	}
	return -1;
}
static bool RadarMenuSelectionValid(int selection) {
	if (selection < 0) return true;
	if (!RadarMenuPage(g_menuPage)) return false;
	for (int row = 0; row < kMenuItemsPerPage; ++row)
		if (RadarMenuSettingIndex(g_menuPage, g_menuSub, row) == selection) return true;
	return false;
}

void RadarMenuEnter() {
	g_radarMenuSel = RadarMenuSettingIndex(g_menuPage, g_menuSub, 0);
}

int RadarMenuSelectionForReturn() {
	return g_radarMenuSel;
}

void RadarMenuRestoreSelection(int selection) {
	if (RadarMenuSelectionValid(selection)) g_radarMenuSel = selection;
}

bool RadarMenuAdjust(int direction) {
	if (g_radarMenuSel < 0 || !RadarMenuSelectionValid(g_radarMenuSel)) return false;
	const int index = g_radarMenuSel, value = skeeto_nav::RadarGet(index);
	const int step = index == 1 || index == 3 || index == 4 || index == 15 ? 5 : 1;
	const int maximum = skeeto_nav::RadarMaximum(index);
	skeeto_nav::RadarSet(index, maximum == 1 ? !value
		: index == 9 ? (value + direction + maximum + 1) % (maximum + 1)
		: ClampAdd(value, direction * step, skeeto_nav::RadarMinimum(index), maximum));
	RadarUserChanged();
	return true;
}

static void RadarMenuBeginEdit(unsigned label) {
	if (RadarRequestEdit(label)) MenuForceClose();
}

bool SupplyRadarMenuKey(int digit) {
	if (!RadarMenuPage(g_menuPage)) return false;
	if (digit == 0) {
		if (g_menuPage == kMenuPageSupplyRadar) {
			MenuNavigate(kMenuPageRoot, 1);
		} else {
			MenuNavigate(kMenuPageSupplyRadar); // filter and layout both open from the radar page
		}
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (g_menuPage == kMenuPageSupplyRadar) {
		const RadarMainMenuItem* item = RadarMainMenuItemAt(g_menuSub, digit - 1);
		if (!item) {
			EngClientCmd("play buttons/button14");
			return true;
		}
		g_radarMenuSel = item->settingIndex;
		if (item->settingIndex >= 0) {
			if (skeeto_nav::RadarMaximum(item->settingIndex) == 1) RadarMenuAdjust(+1);
		} else {
			switch (item->action) {
			case RadarMenuAction::OpenItemFilter:
				MenuNavigate(kMenuPageSupplyRadarItems);
				break;
			case RadarMenuAction::OpenLayout:
				if (skeeto_nav::RadarEnabled()) {
					MenuNavigate(kMenuPageSupplyRadarLayout);
				}
				break;
			case RadarMenuAction::ResetLayout:
				for (int i = skeeto_nav::kRadarLayoutBase; i < skeeto_nav::kRadarSettingCount; ++i)
					skeeto_nav::RadarSet(i, (i - skeeto_nav::kRadarLayoutBase) % 4 == 3 ? 100 : 0);
				RadarUserChanged();
				break;
			case RadarMenuAction::ResetAll:
				skeeto_nav::RadarResetDefaults();
				RadarUserChanged();
				break;
			case RadarMenuAction::PrintStatus:
				RadarConsoleStatus();
				break;
			case RadarMenuAction::None:
				break;
			}
		}
		EngClientCmd("play buttons/button14");
		return true;
	}
	const int index = RadarMenuSettingIndex(g_menuPage, g_menuSub, digit - 1);
	g_radarMenuSel = index;
	if (index >= 0 && skeeto_nav::RadarMaximum(index) == 1) RadarMenuAdjust(+1);
	else if (index < 0 && g_menuPage == kMenuPageSupplyRadarLayout) {
		const int label = RadarMenuItemLabel(g_menuSub, digit - 1, true);
		if (label > 0) RadarMenuBeginEdit((unsigned)label);
	}
	EngClientCmd("play buttons/button14");
	return true;
}

void SupplyRadarMenuPaint(MenuPagePaint& ui) {
	if (!RadarMenuPage(g_menuPage)) return;
	wchar_t buf[192]{};
	const int rh = MenuDesignLineH() + 6;
	const int pages = MenuPageSubCount(g_menuPage);
	const wchar_t* title = g_menuPage == kMenuPageSupplyRadarItems ? UiText(UiId::RadarItemsTitle,L"物资雷达 - 物品")
		: g_menuPage == kMenuPageSupplyRadarLayout ? UiText(UiId::RadarLayoutTitle,L"物资雷达 - 位置调节")
		: g_menuPage == kMenuPageSupplyRadar && g_menuSub == 0 ? UiText(UiId::RadarTitle,L"物资雷达 - 雷达")
		: g_menuPage == kMenuPageSupplyRadar && g_menuSub == 1 ? UiText(UiId::RadarUiTitle,L"物资雷达 - 界面")
		: UiText(UiId::RadarTitle,L"物资雷达");
	swprintf_s(buf, 192, L"%s (%d/%d)", title, g_menuSub + 1, pages);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int rowsY = 52;
	if (g_menuPage == kMenuPageSupplyRadar && g_menuSub == 0)
		rowsY = SurfWrapDesign(rowsY, RGB(255,220,80), UiText(UiId::RadarCredit,
			L"源代码提供by Ragdoll，Skeeto仅负责整合与优化。"), MenuHintGap()) + 8;
	{
		for (int row = 0; row < kMenuItemsPerPage; ++row) {
			const int y = rowsY + row * rh;
			const RadarMainMenuItem* mainItem = g_menuPage == kMenuPageSupplyRadar
				? RadarMainMenuItemAt(g_menuSub, row) : nullptr;
			if (g_menuPage == kMenuPageSupplyRadar && !mainItem) break;
			const int index = mainItem ? mainItem->settingIndex : RadarMenuSettingIndex(g_menuPage, g_menuSub, row);
			if (index >= 0) {
				const wchar_t* name = index < skeeto_nav::kRadarItemBase ? UiText(kRadarUiLabels[index].id, kRadarUiLabels[index].chinese)
					: skeeto_nav::RadarItemName((unsigned)(index - skeeto_nav::kRadarItemBase));
				const int value = skeeto_nav::RadarGet(index);
				const bool toggle = skeeto_nav::RadarMaximum(index) == 1;
				if (toggle) swprintf_s(buf, 192, L"[%d] %s %s", row + 1, name, MenuOnOff(value != 0));
				else swprintf_s(buf, 192, UiText(UiId::RadarAdjustRow,L"[%d] %s [%d]  - / + 调节"), row + 1, name, value);
				ui.Line(y, toggle ? MenuToggleStyle(value != 0) : MenuShortcutMark(buf, _countof(buf), index == g_radarMenuSel, ui.cAdjust), buf);
			} else if (g_menuPage == kMenuPageSupplyRadarItems || g_menuPage == kMenuPageSupplyRadarLayout) {
				const int label = RadarMenuItemLabel(g_menuSub, row, g_menuPage == kMenuPageSupplyRadarLayout);
				if (label < 0) break;
				swprintf_s(buf, 192, g_menuPage == kMenuPageSupplyRadarLayout
					? UiText(UiId::RadarLayoutRow,L"[%d] %s 【进入设置】")
					: UiText(UiId::RadarUnsupportedRow,L"[%d] %s [不支持]"), row + 1, skeeto_nav::RadarItemName((unsigned)label));
				ui.Line(y, g_menuPage == kMenuPageSupplyRadarLayout && skeeto_nav::RadarEnabled() ? ui.cText : ui.cMuted, buf);
			} else if (mainItem) {
				const bool locked = mainItem->action == RadarMenuAction::OpenLayout && !skeeto_nav::RadarEnabled();
				wcsncpy_s(buf, _countof(buf), UiText(mainItem->id, mainItem->text), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), row + 1);
				ui.Line(y, locked ? ui.cMuted : ui.cText, buf);
			}
		}
		const int rowCount = g_menuPage == kMenuPageSupplyRadar
			? RadarMainMenuPageRows(g_menuSub) : kMenuItemsPerPage;
		int y = rowsY + rowCount * rh + 10;
		swprintf_s(buf, 192, L"%s: %s", UiText(UiId::NavStatus,L"状态"), skeeto_nav::RadarStatus());
		ui.Line(y, ui.cHint, buf);
		if (g_menuPage == kMenuPageSupplyRadarLayout && !RadarMenuItemCount(true))
			ui.Line(y + rh, ui.cMuted, UiText(UiId::RadarLayoutEmpty,L"没有开启的物品，请先打开分类与单品筛选。"));
		else SurfWrapDesign(y + rh, ui.cMuted, UiText(UiId::RadarPageHint,L"数字键选择；数值用 - / + 调节；左右键翻页。雷达独立开关，受 Skeeto HUD 隐藏控制。"), MenuHintGap());
	}
	ui.PageNav(pages);
	ui.Footer();
}
