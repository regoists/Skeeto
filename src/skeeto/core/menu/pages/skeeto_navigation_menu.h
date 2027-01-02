#pragma once

#include <cstdlib>
#include "navigation/skeeto_navigation.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "shared/ui_ids/navigation.generated.h"
#include "shared/ui_ids/radar.generated.h"

static const UiTextEntry kNavUiLabels[] = {
	{UiId::NavLabel0, L"小地图显示"},
	{UiId::NavLabel1, L"小地图尺寸"},
	{UiId::NavLabel2, L"小地图半径（码）"},
	{UiId::NavLabel3, L"朝向跟随"},
	{UiId::NavLabel4, L"队友位置"},
	{UiId::NavLabel5, L"水平位置"},
	{UiId::NavLabel6, L"垂直位置"},
	{UiId::NavLabel7, L"不透明度"},
	{UiId::NavLabel8, L"路线导航"},
	{UiId::NavLabel9, L"安全屋候选"},
	{UiId::NavLabel10, L"物资显示"},
	{UiId::NavLabel11, L"物资显示半径（码）"},
	{UiId::NavLabel12, L"弹药堆"},
	{UiId::NavLabel13, L"胆汁瓶"},
	{UiId::NavLabel14, L"燃烧瓶"},
	{UiId::NavLabel15, L"止痛药"},
	{UiId::NavLabel16, L"急救包"},
	{UiId::NavLabel17, L"土制炸弹"},
	{UiId::NavLabel18, L"肾上腺素"},
	{UiId::NavLabel19, L"电击器"},
	{UiId::NavLabel20, L"激光升级"},
	{UiId::NavLabel21, L"全部武器物资"},
	{UiId::NavLabel22, L"未知武器"},
	{UiId::NavLabel23, L"AK 步枪"},
	{UiId::NavLabel24, L"M4 步枪"},
	{UiId::NavLabel25, L"军用狙击枪"},
	{UiId::NavLabel26, L"猎枪"},
	{UiId::NavLabel27, L"MAC 冲锋枪"},
	{UiId::NavLabel28, L"UZI 冲锋枪"},
	{UiId::NavLabel29, L"AWP 狙击枪"},
	{UiId::NavLabel30, L"Scout 狙击枪"},
	{UiId::NavLabel31, L"SCAR 步枪"},
	{UiId::NavLabel32, L"榴弹发射器"},
	{UiId::NavLabel33, L"M60 机枪"},
	{UiId::NavLabel34, L"手枪"},
	{UiId::NavLabel35, L"马格南手枪"},
	{UiId::NavLabel36, L"泵动霰弹枪"},
	{UiId::NavLabel37, L"铬合金霰弹枪"},
	{UiId::NavLabel38, L"自动霰弹枪"},
	{UiId::NavLabel39, L"SPAS 霰弹枪"},
	{UiId::NavLabel40, L"MP5 冲锋枪"},
	{UiId::NavLabel41, L"SG552 步枪"},
	{UiId::NavLabel42, L"近战武器"},
	{UiId::NavLabel43, L"电锯"},
	{UiId::NavLabel44, L"世界路线提示"},
	{UiId::NavLabel45, L"小地图与路线刷新率（FPS）"},
	{UiId::NavLabel46, L"小地图样式"},
	{UiId::NavLabel47, L"路线箭头颜色"},
	{UiId::NavLabel48, L"路线 HUD 横向位置"},
	{UiId::NavLabel49, L"路线 HUD 纵向位置"},
	{UiId::NavLabel50, L"小地图形状"},
	{UiId::NavLabel51, L"路线导航 HUD"},
	{UiId::NavLabel52, L"物资标记样式"},
	{UiId::RadarItem32, L"油桶"},
	{UiId::RadarItem33, L"烟花箱"},
	{UiId::RadarItem35, L"可乐"},
	{UiId::RadarItem36, L"侏儒"},
	{UiId::RadarItem37, L"高爆弹"},
	{UiId::RadarItem38, L"燃烧弹"},
	{UiId::NavHeightWindow, L"高度窗口（上下各）"},
	{UiId::NavEnemies, L"敌人位置（仅 PvE）"},
};
static_assert(sizeof(kNavUiLabels)/sizeof(kNavUiLabels[0]) == skeeto_nav::kSettingCount, "navigation menu labels");
struct NavCategoryItem {
	UiToken labelId;
	const wchar_t* fallback;
	int targetPage;
};
static constexpr NavCategoryItem kNavCategoryItems[] = {
	{UiId::NavDisplayRoot, L"[1] 小地图显示与布局 【进入设置】", kMenuPageNavDisplay},
	{UiId::NavRouteRoot, L"[2] 路线导航与安全屋 【进入设置】", kMenuPageNavRoute},
	{UiId::NavSuppliesRoot, L"[3] 物资类别筛选 【进入设置】", kMenuPageNavSupplies},
	{UiId::NavWeaponsRoot, L"[4] 具体枪械筛选 【进入设置】", kMenuPageNavWeapons},
};
static constexpr int NavCategoryItemCount() {
	return static_cast<int>(sizeof(kNavCategoryItems) / sizeof(kNavCategoryItems[0]));
}
static constexpr bool NavCategoryItemsUnique() {
	for (int i = 0; i < NavCategoryItemCount(); ++i)
		for (int j = i + 1; j < NavCategoryItemCount(); ++j)
			if (kNavCategoryItems[i].targetPage == kNavCategoryItems[j].targetPage) return false;
	return true;
}
static_assert(NavCategoryItemCount() == 4, "navigation root item count changed; review key mapping");
static_assert(NavCategoryItemsUnique(), "duplicate navigation root target page");
// Row arrays hold a setting index, or one of these action rows.
static constexpr int kNavRowEditMap = -4; // -1 is an empty digit slot.
static constexpr int kNavRowReload = -2;
static constexpr int kNavRowWorldEdit = -3;
static constexpr int kNavDisplaySettings[] = {0, 50, 46, 45, 1, 2, 3, 4, 60, 5, 6, 7, 52, kNavRowEditMap, 59};
static_assert([]() constexpr {
	bool height = false, edit = false;
	for (int i = 0; i < (int)_countof(kNavDisplaySettings); ++i) {
		const int id = kNavDisplaySettings[i];
		if (id == kNavRowEditMap) edit = true;
		else if (id < 0 || id >= (int)_countof(kNavUiLabels)) return false;
		if (id == skeeto_nav::kHeightWindowSetting) height = true;
		for (int j = 0; j < i; ++j) if (id == kNavDisplaySettings[j]) return false;
	}
	return height && edit;
}(), "invalid navigation display settings");
static constexpr int kNavDisplayItemCount = (int)_countof(kNavDisplaySettings);
static constexpr int kNavRefreshSetting = 45;
static constexpr int kNavStyleSetting = 46;
static constexpr int kNavShapeSetting = 50;
static constexpr int kNavArrowColorSetting = 47;
static constexpr int kNavWorldHudSetting = 51;
static constexpr int kNavItemStyleSetting = 52;
static constexpr int kNavRouteRows[] = {8, 9, 44, kNavRowReload, kNavArrowColorSetting, kNavWorldHudSetting, kNavRowWorldEdit};
extern int g_navMenuSel;
static const wchar_t* NavArrowColorName(int value) {
	static const UiTextEntry names[] = {
		{UiId::NavArrowColor0, L"青绿"}, {UiId::NavArrowColor1, L"绿色"}, {UiId::NavArrowColor2, L"黄色"},
		{UiId::NavArrowColor3, L"橙色"}, {UiId::NavArrowColor4, L"蓝色"}, {UiId::NavArrowColor5, L"紫色"},
		{UiId::NavArrowColor6, L"白色"},
	};
	value = value < 0 || value >= 7 ? 0 : value;
	return UiText(names[value].id, names[value].chinese);
}
static constexpr int kNavSuppliesFirstSetting = 10;
static constexpr int kNavSuppliesEndSetting = 22;
static constexpr int kNavBasicSupplyCount = kNavSuppliesEndSetting - kNavSuppliesFirstSetting;
static constexpr int kNavSupplyCount = kNavBasicSupplyCount + skeeto_nav::kExtraSupplyCount;
static constexpr int kNavWeaponsFirstSetting = 22;
static constexpr int kNavWeaponsEndSetting = 44;
static constexpr int NavMenuPageCount(int page) {
	if (page == kMenuPageNavDisplay) return MenuPageCountForItems(kNavDisplayItemCount);
	if (page == kMenuPageNavSupplies)
		return MenuPageCountForItems(kNavSupplyCount);
	if (page == kMenuPageNavWeapons)
		return MenuPageCountForItems(kNavWeaponsEndSetting - kNavWeaponsFirstSetting);
	return 1;
}
static_assert(MenuPageCountForItems(kNavSupplyCount) == 2,
	"navigation supply setting range should span two pages");
static_assert(MenuPageCountForItems(kNavWeaponsEndSetting - kNavWeaponsFirstSetting) == 3,
	"navigation weapon setting range should span three pages");
static int NavMenuSettingIndexForRow(int page, int sub, int row) {
	if (row < 0 || row >= kMenuItemsPerPage) return -1;
	switch (page) {
	case kMenuPageNavDisplay: {
		const int item = sub * kMenuItemsPerPage + row;
		return item >= 0 && item < kNavDisplayItemCount ? kNavDisplaySettings[item] : -1;
	}
	case kMenuPageNavRoute:
		return row < (int)_countof(kNavRouteRows) ? kNavRouteRows[row] : -1;
	case kMenuPageNavSupplies: {
		const int item = sub * kMenuItemsPerPage + row;
		if (item < 0 || item >= kNavSupplyCount) return -1;
		return item < kNavBasicSupplyCount ? kNavSuppliesFirstSetting + item
			: skeeto_nav::kExtraSupplyFirst + item - kNavBasicSupplyCount;
	}
	case kMenuPageNavWeapons: {
		const int index = kNavWeaponsFirstSetting + sub * kMenuItemsPerPage + row;
		return index < kNavWeaponsEndSetting ? index : -1;
	}
	default: return -1;
	}
}
static int NavMenuPageRows(int page, int sub) {
	if (page == kMenuPageNavDisplay) { const int remaining = kNavDisplayItemCount - sub * kMenuItemsPerPage; return remaining > 0 ? (remaining < kMenuItemsPerPage ? remaining : kMenuItemsPerPage) : 0; }
	if (page == kMenuPageNavRoute) return (int)_countof(kNavRouteRows);
	const int pageCount = NavMenuPageCount(page);
	if (sub < 0 || sub >= pageCount) return 0;
	const int count = page == kMenuPageNavSupplies ? kNavSupplyCount
		: page == kMenuPageNavWeapons ? kNavWeaponsEndSetting - kNavWeaponsFirstSetting : 0;
	const int remaining = count - sub * kMenuItemsPerPage;
	return remaining < kMenuItemsPerPage ? remaining : kMenuItemsPerPage;
}
static bool NavMenuAdjustable(int index) {
	return index == kNavArrowColorSetting || index == kNavShapeSetting || index == kNavStyleSetting
		|| index == kNavItemStyleSetting || skeeto_nav::Maximum(index) != 1;
}
static int NavMenuPageFirstSetting(int page, int sub) {
	if (page == kMenuPageNavDisplay) return -1;
	if (page == kMenuPageNavRoute) return 8;
	if (page == kMenuPageNavSupplies) return NavMenuSettingIndexForRow(page, sub, 0);
	if (page == kMenuPageNavWeapons) return kNavWeaponsFirstSetting + sub * kMenuItemsPerPage;
	return -1;
}
static bool NavMenuHasSettingSelection() {
	// Action rows and the direct minimap toggle are not adjusted with -/+.
	if (g_navMenuSel <= 0 || g_navMenuSel >= skeeto_nav::kSettingCount) return false;
	for (int row = 0; row < NavMenuPageRows(g_menuPage, g_menuSub); ++row)
		if (NavMenuSettingIndexForRow(g_menuPage, g_menuSub, row) == g_navMenuSel) return true;
	return false;
}
static int NavMenuStep(int index) {
	switch (index) {
	case 1: return 20; case 2: return 100; case 5: case 6: return 250;
	case 7: return 10; case 11: return 100; case kNavRefreshSetting: return 5;
	case skeeto_nav::kHeightWindowSetting: return 16; default: return 1;
	}
}
void NavMenuAdjust(int direction);

void NavMenuAdjust(int direction);
bool NavigationMenuKey(int digit);

struct MenuPagePaint;
void NavigationMenuPaint(MenuPagePaint& ui);
void RouteProgressHudMenuPaint(MenuPagePaint& ui);

bool RouteProgressHudMenuKey(int digit);
bool RouteProgressHudMenuAdjust(int dir);
