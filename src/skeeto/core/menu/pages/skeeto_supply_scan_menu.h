#pragma once

#include <cstdlib>
#include "shared/ui_ids/scan.generated.h"
#include "menu/shell/skeeto_menu_page.h"
#include "clientux/scan/skeeto_clientux_scan_kinds.h"
#include "clientux/scan/skeeto_clientux_scan.h"

enum class SupplyScanMenuAction : unsigned char {
	Toggle, AdjustRadius, AdjustHold, ColorHealth, ColorAmmo, ColorThrow, ColorWeapon, ToggleSound, ToggleFx,
	AdjustLimit, OpenFilter, OpenHud,
};
struct SupplyScanMenuItem { UiToken id; const wchar_t* text; SupplyScanMenuAction action; };
inline constexpr SupplyScanMenuItem kSupplyScanMenuItems[] = {
	{UiId::SupplyScanToggle, L"[1] 物资扫描 %s", SupplyScanMenuAction::Toggle},
	{UiId::SupplyScanRadius, L"[2] 扫描半径 【%d】", SupplyScanMenuAction::AdjustRadius},
	{UiId::SupplyScanHold, L"[3] 描边持续 【%d 秒】", SupplyScanMenuAction::AdjustHold},
	{UiId::SupplyScanColorHealth, L"[4] 治疗物资 【%s】", SupplyScanMenuAction::ColorHealth},
	{UiId::SupplyScanColorAmmo, L"[5] 弹药与升级 【%s】", SupplyScanMenuAction::ColorAmmo},
	{UiId::SupplyScanColorThrow, L"[6] 投掷物 【%s】", SupplyScanMenuAction::ColorThrow},
	{UiId::SupplyScanColorWeapon, L"[7] 武器 【%s】", SupplyScanMenuAction::ColorWeapon},
	{UiId::SupplyScanSound, L"[8] 扫描音效 %s", SupplyScanMenuAction::ToggleSound},
	{UiId::SupplyScanFx, L"[9] 扫描特效 %s", SupplyScanMenuAction::ToggleFx},
	{UiId::SupplyScanLimit, L"[1] 最多保留 【%d】", SupplyScanMenuAction::AdjustLimit},
	{UiId::SupplyScanFilterEntry, L"[2] 物资过滤 【进入设置】", SupplyScanMenuAction::OpenFilter},
	{UiId::SupplyScanHudEntry, L"[3] 扫描结果 HUD 【进入设置】", SupplyScanMenuAction::OpenHud},
};
inline constexpr int SupplyScanMenuCount() { return (int)_countof(kSupplyScanMenuItems); }
inline constexpr int SupplyScanMenuPageCount() {
	return (SupplyScanMenuCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}
static_assert(SupplyScanMenuCount() == 12 && SupplyScanMenuPageCount() == 2,
	"supply scan settings fill page 1 before page 2");
inline constexpr bool SupplyScanAdjustable(SupplyScanMenuAction action) {
	return action == SupplyScanMenuAction::AdjustRadius || action == SupplyScanMenuAction::AdjustHold
		|| action == SupplyScanMenuAction::AdjustLimit
		|| action == SupplyScanMenuAction::ColorHealth || action == SupplyScanMenuAction::ColorAmmo
		|| action == SupplyScanMenuAction::ColorThrow || action == SupplyScanMenuAction::ColorWeapon;
}
inline const SupplyScanMenuItem* SupplyScanMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kSupplyScanMenuItems, subpage, digit);
}

struct SupplyScanFilterCatItem { UiToken id; const wchar_t* text; int cat; };
inline const SupplyScanFilterCatItem kSupplyScanFilterCatItems[] = {
	{UiId::SupplyScanFilterMedical, L"[1] 医疗道具 【进入设置】", 0},
	{UiId::SupplyScanFilterThrow, L"[2] 投掷物 【进入设置】", 1},
	{UiId::SupplyScanFilterGun, L"[3] 枪械 【进入设置】", 2},
	{UiId::SupplyScanFilterMelee, L"[4] 近战 【进入设置】", 3},
	{UiId::SupplyScanFilterAmmo, L"[5] 弹药与升级 【进入设置】", 4},
};

enum class SupplyScanHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct SupplyScanHudMenuItem { SupplyScanHudMenuAction action; };
static constexpr SupplyScanHudMenuItem kSupplyScanHudMenuItems[] = {
	{SupplyScanHudMenuAction::Toggle}, {SupplyScanHudMenuAction::AdjustScale},
	{SupplyScanHudMenuAction::ResetPosition},
};

int SupplyScanCatKindCount(int cat);
const SupplyScanKindDef* SupplyScanFilterKindAt(int cat, int itemIndex);
int SupplyScanFilterPageCount();

extern int g_supplyScanFilterCat;

// A visit that did not stay on this page starts at the category list.
void SupplyScanFilterFreshEntry();

bool SupplyScanMenuKey(int digit);
bool SupplyScanMenuAdjust(int direction);

struct MenuPagePaint;
void SupplyScanMenuPaintBundle(MenuPagePaint& ui);
