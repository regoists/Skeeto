#pragma once
#include "menu/shell/skeeto_menu_page.h"
#include "shared/ui_ids/client.generated.h"

struct MenuPagePaint;

bool CrashGuardHubMenuKey(int digit);
bool CrashGuardHubMenuAdjust(int dir);
bool CacheHudMenuAdjust(int dir);

enum class CrashGuardMenuAction : unsigned char {
	CycleCacheLimit,
	CycleIndexBuffer,
	OpenCacheOffload,
	ToggleNoModelDecals,
	ToggleAutoClearDatacache,
	ClearDatacacheNow,
	OpenClearDecals,
};
struct CrashGuardMenuItem {
	CrashGuardMenuAction action;
	UiToken labelId;
	const wchar_t* label;
};
static constexpr CrashGuardMenuItem kCrashGuardMenuItems[] = {
	{CrashGuardMenuAction::CycleCacheLimit, UiId::CrashGuardCacheRow, L"[1] Datacache 上限 [%s]"},
	{CrashGuardMenuAction::CycleIndexBuffer, UiId::CrashGuardIndexRow, L"[2] index_buffer_size [%s]"},
	{CrashGuardMenuAction::OpenCacheOffload, UiId::CacheOffloadEntry, L"[3] 缓存搬运 【进入设置】"},
	{CrashGuardMenuAction::ToggleNoModelDecals, UiId::CrashGuardNoDecalsRow, L"[4] 禁止生成贴花 %s"},
	{CrashGuardMenuAction::ToggleAutoClearDatacache, UiId::Text_e6066de5, L"[5] 自动清理 datacache %s"},
	{CrashGuardMenuAction::ClearDatacacheNow, UiId::MemoryClearNow, L"[6] 手动清理 datacache"},
	{CrashGuardMenuAction::OpenClearDecals, UiId::CrashGuardClearDecalsEntry, L"[7] 自动清理弹孔血迹 【进入设置】 %s"},
};
static const CrashGuardMenuItem* CrashGuardMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kCrashGuardMenuItems, subpage, digit);
}

enum class ClearDecalsMenuAction : unsigned char { ToggleEnabled, CycleInterval };
struct ClearDecalsMenuItem {
	ClearDecalsMenuAction action;
	UiToken labelId;
	const wchar_t* label;
};
static constexpr ClearDecalsMenuItem kClearDecalsMenuItems[] = {
	{ClearDecalsMenuAction::ToggleEnabled, UiId::CrashGuardAutoClearDecalsRow, L"[1] 自动清理弹孔血迹 %s"},
	{ClearDecalsMenuAction::CycleInterval, UiId::CrashGuardClearDecalsIntervalRow, L"[2] 清理间隔 [%d 秒]"},
};
static const ClearDecalsMenuItem* ClearDecalsMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kClearDecalsMenuItems, subpage, digit);
}

enum class CacheOffloadMenuAction : unsigned char { Toggle, Reclaim, Report, ToggleHud, AdjustHudScale, ResetHudPosition };
struct CacheOffloadMenuItem { CacheOffloadMenuAction action; };
static constexpr CacheOffloadMenuItem kCacheOffloadMenuItems[] = {
	{CacheOffloadMenuAction::Toggle}, {CacheOffloadMenuAction::Reclaim}, {CacheOffloadMenuAction::Report},
	{CacheOffloadMenuAction::ToggleHud}, {CacheOffloadMenuAction::AdjustHudScale}, {CacheOffloadMenuAction::ResetHudPosition},
};

void CrashGuardHubMenuPaint(MenuPagePaint& ui);
