#include "menu/pages/skeeto_crash_guard_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/system.generated.h"
#include "skeeto_version.generated.h"
#include "clientux/system/skeeto_crash_guard_runtime.h"
#include "settings/skeeto_perf_guard_settings.h"
#include "hud/satellite/skeeto_cache_offload_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "platform/skeeto_cache_offload.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "hud/satellite/skeeto_memory_hud.h"
#include "settings/skeeto_client_visual_settings.h"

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
			MemoryHudToggleAutoClear();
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
			if (g_optCrashGuardAutoClearDecals) CrashGuardResetDecalSchedule();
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
			CacheOffloadRequestReport();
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

void CrashGuardHubMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageCrashGuard && g_menuPage != kMenuPageClearDecals &&
	    g_menuPage != kMenuPageCacheOffload)
		return;
	wchar_t buf[192]{};
	if (g_menuPage == kMenuPageCrashGuard) {

		ui.Line(10, ui.cTitle, UiText(UiId::CrashGuardTitle, L"防闪退功能集成"));
		ui.Rule();
		int y = 52;
		y = SurfWrapDesign(y, RGB(255, 205, 55),
		    UiText(UiId::CrashGuardPlatformHint,
		        L"skeeto对l4d2常用的一些崩溃补丁做了集成，如果你已经使用了其他平台的对应功能，请不要再开启对应的选项。"),
		    MenuHintGap());
		wchar_t cache[48]{}, indices[48]{};
		CrashGuardStatusText status;
		CrashGuardDescribeState(status);
		if (g_optCrashGuardCacheMb)
			swprintf_s(cache, L"%d MB", g_optCrashGuardCacheMb);
		else
			wcscpy_s(cache, UiText(UiId::CrashGuardNoChange, L"不改"));
		if (g_optCrashGuardIndexCount)
			swprintf_s(indices, L"%d", g_optCrashGuardIndexCount);
		else
			wcscpy_s(indices, UiText(UiId::CrashGuardNoChange, L"不改"));
		const int crashGuardLh = MenuDesignLineH();
		for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
			const CrashGuardMenuItem* item = CrashGuardMenuItemAt(g_menuSub, digit);
			if (!item) break;
			switch (item->action) {
			case CrashGuardMenuAction::CycleCacheLimit:
				swprintf_s(buf, 192, UiText(item->labelId, item->label), cache);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust), buf);
				y += crashGuardLh + 6;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CrashGuardCachePlatformHint, L"即类似于Left4Neko平台的Datacache上限解禁。"),
				    MenuHintGap());
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CrashGuardCacheDetails,
				        L"默认不改，切换后须重启游戏。内存 HUD 可核验上限；不会预分配内存。"),
				    MenuHintGap());
				swprintf_s(buf, 192, UiText(UiId::CrashGuardCacheState, L"本次启动 Datacache: %s"), status.cache);
				y = SurfWrapDesign(y, ui.cMuted, buf, MenuHintGap());
				y += 12;
				break;
			case CrashGuardMenuAction::CycleIndexBuffer:
				swprintf_s(buf, 192, UiText(item->labelId, item->label), indices);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust), buf);
				y += crashGuardLh + 6;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CrashGuardIndexPlatformHint,
				        L"即类似于Left4Neko/Necola/L4D2Fix平台的顶点上限解禁。"),
				    MenuHintGap());
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CrashGuardIndexDetectHint, L"实际容量检测: skeeto_crashguard_status"),
				    MenuHintGap());
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CrashGuardIndexDetails,
				        L"默认不改，切换后须重启游戏。65535 对齐为 65536；画面异常请降档。"),
				    MenuHintGap());
				swprintf_s(buf, 192, UiText(UiId::CrashGuardIndexState, L"本次启动索引缓冲: %s"), status.index);
				y = SurfWrapDesign(y, ui.cMuted, buf, MenuHintGap());
				y += 12;
				break;
			case CrashGuardMenuAction::OpenCacheOffload:
				wcsncpy_s(buf, _countof(buf), UiText(item->labelId, item->label), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, ui.cText, buf);
				y += crashGuardLh + 6;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CrashGuardOffloadPlatformHint, L"即类似于L4D2Evolved平台的缓存回收功能。"),
				    MenuHintGap());
				y += 8;
				break;
			case CrashGuardMenuAction::ToggleNoModelDecals:
				swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(g_optClientNoModelDecals));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuToggleStyle(g_optClientNoModelDecals), buf);
				y += crashGuardLh + 6;
				y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_c57ab6e4, L"    防止顶点上限弹窗闪退。"),
				    MenuHintGap());
				y += 8;
				break;
			case CrashGuardMenuAction::ToggleAutoClearDatacache:
				swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(g_optClientAutoClearDatacache));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuToggleStyle(g_optClientAutoClearDatacache), buf);
				y += crashGuardLh + 6;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::Text_8a849dbe,
				        L"    独立监测，不要求开启内存显示 HUD。可用虚拟内存低于 300MB 或 datacache 达到当前上限的 90% 时清理未锁定缓存；可能短暂卡顿，至少间隔 10 分钟。手动指令：skeeto_clear_datacache。"),
				    MenuHintGap());
				break;
			case CrashGuardMenuAction::ClearDatacacheNow:
				wcsncpy_s(buf, _countof(buf), UiText(item->labelId, item->label), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, ui.cText, buf);
				y += crashGuardLh + 6;
				break;
			case CrashGuardMenuAction::OpenClearDecals:
				swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(g_optCrashGuardAutoClearDecals));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, ui.cText, buf);
				y += crashGuardLh + 6;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CrashGuardClearDecalsEntryHint, L"    进入子页开关定时清理，并调节清理间隔。"),
				    MenuHintGap());
				break;
			default:
				buf[0] = L'\0';
				break;
			}
		}
		ui.Footer();

	} else if (g_menuPage == kMenuPageClearDecals) {

		ui.Line(10, ui.cTitle, UiText(UiId::CrashGuardClearDecalsTitle, L"自动清理弹孔血迹"));
		ui.Rule();
		int y = 52;
		y = SurfWrapDesign(y, ui.cHint,
		    UiText(UiId::CrashGuardAutoClearDecalsHint,
		        L"    周期性执行 r_cleardecals，清除世界上的弹孔和血迹；可能有一闪。与「禁止生成贴花」独立，可同时开。"),
		    MenuHintGap());
		y += 8;
		const int lh = MenuDesignLineH();
		for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
			const ClearDecalsMenuItem* item = ClearDecalsMenuItemAt(g_menuSub, digit);
			if (!item) break;
			switch (item->action) {
			case ClearDecalsMenuAction::ToggleEnabled:
				swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(g_optCrashGuardAutoClearDecals));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuToggleStyle(g_optCrashGuardAutoClearDecals), buf);
				y += lh + 6;
				break;
			case ClearDecalsMenuAction::CycleInterval:
				swprintf_s(buf, 192, UiText(item->labelId, item->label), g_optCrashGuardClearDecalsInterval);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust), buf);
				y += lh + 6;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CrashGuardClearDecalsIntervalHint, L"    循环 30 / 60 / 90 / 120 秒，默认 60。"),
				    MenuHintGap());
				break;
			default:
				break;
			}
		}
		ui.Footer();

	} else if (g_menuPage == kMenuPageCacheOffload) {

		ui.Line(10, ui.cTitle, UiText(UiId::CacheOffloadTitle, L"缓存搬运"));
		ui.Rule();
		int y = 52;
		y = SurfWrapDesign(y, RGB(255, 205, 55),
		    UiText(UiId::CrashGuardPlatformHint,
		        L"skeeto对l4d2常用的一些崩溃补丁做了集成，如果你已经使用了其他平台的对应功能，请不要再开启对应的选项。"),
		    MenuHintGap());
		const auto s = skeeto_cache::ReadSnapshot();
		for (int i = 0; i < (int)_countof(kCacheOffloadMenuItems); ++i) {
			const int digit = i + 1;
			switch (kCacheOffloadMenuItems[i].action) {
			case CacheOffloadMenuAction::Toggle: {
				swprintf_s(buf, 192, UiText(UiId::CacheOffloadToggle, L"[1] 缓存搬运 %s"),
				    MenuOnOff(g_optCacheOffload));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, MenuToggleStyle(g_optCacheOffload), buf);
				y += MenuDesignLineH() + 4;
				y = SurfWrapDesign(y, RGB(255, 205, 55),
				    UiText(UiId::CacheOffloadRestart, L"默认关闭，改开关后须完全退出并重启游戏。"), MenuHintGap());
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CacheOffloadDescription,
				        L"将部分闲置模型顶点、大动画块和完整声音缓存外置，访问时取回；小动画池、锁定项等仍留在游戏，不保证节省数百 MB。"),
				    MenuHintGap());
				swprintf_s(buf, 192, UiText(UiId::CacheOffloadStateRow, L"本次启动: %s"),
				    CacheOffloadStateName(s.status));
				y = SurfWrapDesign(y, ui.cMuted, buf, MenuHintGap());
				swprintf_s(buf, 192, UiText(UiId::CacheOffloadLiveRow, L"当前外置 %.2f MB / %u 项; 取回 %u 次"),
				    (s.meshBytes + s.animationBytes + s.audioBytes) / 1048576.0, s.coldItems, s.restores);
				y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
				y += 8;
				break;
			}
			case CacheOffloadMenuAction::Reclaim: {
				wcsncpy_s(buf, _countof(buf),
				    !s.reclaiming ? UiText(UiId::CacheOffloadReclaim, L"[2] 回收已搬运缓存")
				                  : UiText(UiId::CacheOffloadReclaimBusy, L"[2] 回收已搬运缓存 【进行中】"),
				    _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, s.status == skeeto_cache::Status::Ready || s.coldItems ? ui.cText : ui.cMuted, buf);
				y += MenuDesignLineH() + 4;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CacheOffloadReclaimHint, L"分批清理本模块的闲置外置缓存，再访问时由游戏重载。"),
				    MenuHintGap());
				y += 8;
				break;
			}
			case CacheOffloadMenuAction::Report: {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::CacheOffloadStatusAction, L"[3] 输出缓存状态到控制台"),
				    _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, ui.cText, buf);
				y += MenuDesignLineH() + 4;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CacheOffloadStatusHint,
				        L"skeeto_cache_status 可查看各类接入、源缓存、锁定量及取回次数。"),
				    MenuHintGap());
				y += 8;
				break;
			}
			case CacheOffloadMenuAction::ToggleHud: {
				swprintf_s(buf, 192, UiText(UiId::CacheHudToggle, L"[4] 缓存搬运 HUD %s"),
				    MenuOnOff(g_optCacheOffloadHud));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, g_optCacheOffload ? MenuToggleStyle(g_optCacheOffloadHud) : ui.cMuted, buf);
				y += MenuDesignLineH() + 4;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CacheHudToggleHint,
				        L"默认关闭，依赖缓存搬运总开关。当前外置不等于 AV 净节省；设置页显示标为示例的演示数据。"),
				    MenuHintGap());
				y += 8;
				break;
			}
			case CacheOffloadMenuAction::AdjustHudScale: {
				swprintf_s(buf, 192,
				    UiText(UiId::CacheHudSize, L"[5] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+`-`/`=`"),
				    g_cacheHudScale, g_cacheHudFont);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, g_optCacheOffload ? MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust) : ui.cMuted,
				    buf);
				y += MenuDesignLineH() + 4;
				y = SurfWrapDesign(y, ui.cHint,
				    UiText(UiId::CacheHudSizeHint,
				        L"方向键全屏挪位置，Shift 大步。维护均/峰为最近窗口，取回峰为本次启动观测最高值；仅覆盖本模块计时范围。"),
				    MenuHintGap());
				y += 8;
				break;
			}
			case CacheOffloadMenuAction::ResetHudPosition: {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::CacheHudReset, L"[6] 复位 HUD 位置（右上）"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, g_optCacheOffload ? ui.cText : ui.cMuted, buf);
				break;
			}
			default:
				break;
			}
		}
		ui.Footer();
	}
}
