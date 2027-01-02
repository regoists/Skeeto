#include "menu/pages/skeeto_crash_guard_menu.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "platform/skeeto_cache_offload.h"
#include "settings/skeeto_clientux_settings.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "settings/skeeto_client_visual_settings.h"
#include "menu/pages/skeeto_tab_board_menu_externs.h"

bool CrashGuardHubMenuKey(int digit) {
	if (g_menuPage == kMenuPageCrashGuard) {
		if (digit == 0) {
			MenuNavigate(kMenuPageRoot, 1);
			return true;
		}
		const CrashGuardMenuItem* item = CrashGuardMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case CrashGuardMenuAction::OpenCacheOffload:
			MenuNavigate(kMenuPageCacheOffload);
			EngClientCmd("play buttons/button14");
			return true;
		case CrashGuardMenuAction::ToggleNoModelDecals:
			g_optClientNoModelDecals = !g_optClientNoModelDecals;
			ClientUxApplyForceCvars(true);
			SaveSettings();
			EngClientCmd("play buttons/button14");
			return true;
		case CrashGuardMenuAction::ToggleAutoClearDatacache:
			g_optClientAutoClearDatacache = !g_optClientAutoClearDatacache;
			if (!g_optClientAutoClearDatacache)
				MemoryHudCancelAutoClearPending();
			SaveSettings();
			EngClientCmd("play buttons/button14");
			return true;
		case CrashGuardMenuAction::ClearDatacacheNow:
			MemoryHudRequestManualClear();
			EngClientCmd("play buttons/button14");
			return true;
		case CrashGuardMenuAction::OpenClearDecals:
			MenuNavigate(kMenuPageClearDecals);
			EngClientCmd("play buttons/button14");
			return true;
		case CrashGuardMenuAction::CycleCacheLimit:
		case CrashGuardMenuAction::CycleIndexBuffer:
			break;
		default:
			return true;
		}
		return MenuSelectChoice(digit);
	}
	if (g_menuPage == kMenuPageClearDecals) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCrashGuard);
			return true;
		}
		const ClearDecalsMenuItem* item = ClearDecalsMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ClearDecalsMenuAction::ToggleEnabled:
			g_optCrashGuardAutoClearDecals = !g_optCrashGuardAutoClearDecals;
			if (g_optCrashGuardAutoClearDecals) {
				g_crashGuardClearDecalsImmediate = true;
				g_crashGuardClearDecalsLastAt = 0;
			} else {
				g_crashGuardClearDecalsImmediate = false;
			}
			break;
		case ClearDecalsMenuAction::CycleInterval:
			return MenuSelectChoice(digit);
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageCacheOffload) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCrashGuard);
			return true;
		}
		const CacheOffloadMenuItem* item = MenuRowAt(kCacheOffloadMenuItems, 0, digit);
		if (!item) return true;
		bool changed = false;  // reclaim and report are actions, not settings
		switch (item->action) {
		case CacheOffloadMenuAction::Toggle:
			g_optCacheOffload = !g_optCacheOffload;
			changed = true;
			break;
		case CacheOffloadMenuAction::Reclaim: {
			const auto s = skeeto_cache::ReadSnapshot();
			if (s.reclaiming || (s.status != skeeto_cache::Status::Ready && !s.coldItems)) return true;
			skeeto_cache::RequestReclaim();
			break;
		}
		case CacheOffloadMenuAction::Report:
			g_cacheOffloadReportRequested.store(true, std::memory_order_release);
			break;
		case CacheOffloadMenuAction::ToggleHud:
		case CacheOffloadMenuAction::AdjustHudScale:
		case CacheOffloadMenuAction::ResetHudPosition:
			if (!g_optCacheOffload) return true;
			if (item->action == CacheOffloadMenuAction::ToggleHud)
				g_optCacheOffloadHud = !g_optCacheOffloadHud;
			else if (item->action == CacheOffloadMenuAction::AdjustHudScale)
				return MenuSelectChoice(digit);
			else {
				g_cacheHudAlign = 1;
				g_cacheHudAbs = false;
				g_cacheHudOffX = 24;
				g_cacheHudOffY = 168;
			}
			ClampCacheOffloadHud();
			changed = true;
			break;
		}
		if (changed) {
			CacheOffloadHudInvalidateFont();
			RequestDeferredSettingsSave(GetTickCount() + 400u);
		}
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}

bool CacheHudMenuAdjust(int dir) {
	const auto* item = MenuRowAt(kCacheOffloadMenuItems, g_menuSub, MenuChoiceDigit());
	if (!g_optCacheOffload || !item || item->action != CacheOffloadMenuAction::AdjustHudScale) return false;
	if (MenuFontAdjustHeld())
		g_cacheHudFont = ClampAdd(g_cacheHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
	else
		g_cacheHudScale = ClampAdd(g_cacheHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
	ClampCacheOffloadHud();
	CacheOffloadHudInvalidateFont();
	RequestDeferredSettingsSave(GetTickCount() + 400u);
	return true;
}

bool CrashGuardHubMenuAdjust(int dir) {
	const int digit = MenuChoiceDigit();
	if (!digit) return false;
	if (g_menuPage == kMenuPageCrashGuard) {
		const auto* item = CrashGuardMenuItemAt(g_menuSub, digit);
		if (!item || (item->action != CrashGuardMenuAction::CycleCacheLimit
			&& item->action != CrashGuardMenuAction::CycleIndexBuffer)) return false;
		const int cacheChoices[] = {0, 512, 1024, 2048};
		const int indexChoices[] = {0, 32768, 65535, 131072};
		const bool cacheChoice = item->action == CrashGuardMenuAction::CycleCacheLimit;
		int& selected = cacheChoice ? g_optCrashGuardCacheMb : g_optCrashGuardIndexCount;
		const int* choices = cacheChoice ? cacheChoices : indexChoices;
		int current = 0;
		for (int i = 0; i < 4; ++i)
			if (choices[i] == selected) current = i;
		selected = choices[(current + dir + 4) % 4];
		RequestDeferredSettingsSave(GetTickCount() + 400u);
		EngClientCmd("play buttons/button14");
		return true;
	}
	const auto* item = ClearDecalsMenuItemAt(g_menuSub, digit);
	if (g_menuPage != kMenuPageClearDecals || !item || item->action != ClearDecalsMenuAction::CycleInterval) return false;
	static constexpr int intervals[] = {30, 60, 90, 120};
	g_optCrashGuardClearDecalsInterval = MenuCycleValue(intervals, g_optCrashGuardClearDecalsInterval, dir);
	SaveSettings();
	return true;
}
