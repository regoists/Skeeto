#include "menu/pages/skeeto_local_listen_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "navigation/skeeto_navigation.h"
#include "clientux/combat/skeeto_tongue_dodge.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/listen.generated.h"
#include "skeeto_version.generated.h"
#include "settings/skeeto_listen_local_settings.h"
#include "menu/pages/skeeto_local_listen_menu_externs.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "clientux/listen/skeeto_listen_slots_policy.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_runtime.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_clientux_settings.h"
#include "menu/pages/skeeto_tab_board_menu_externs.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "clientux/system/skeeto_local_play.h"
#include "settings/skeeto_client_visual_settings.h"

static void LocalListenMenuAdjustFootsteps(int delta) {
	if (!ListenDetectHost()) return;
	int level = g_optLocalDebugFootsteps;
	if (level < 1 || level > 3) level = 1;
	else level = 1 + ((level - 1 + (delta < 0 ? 2 : 1)) % 3);
	g_optLocalDebugFootsteps = level;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

bool LocalListenHubMenuAdjust(int direction) {
	if (g_menuPage == kMenuPageLocalDirector) {
		if (MenuFontAdjustHeld()) {
			g_localDirectorFont = ClampAdd(g_localDirectorFont, direction * kHudFontStep, kHudFontMin, kHudFontMax);
			ClampLocalDirectorHud();
			SaveSettings();
		} else {
			MenuBumpHudScale(g_localDirectorScale, direction * kHudScaleStep);
		}
		return true;
	}
	if (g_menuPage == kMenuPageLocalDebugCvars && g_menuSub == 0) {
		LocalListenMenuAdjustFootsteps(direction);
		return true;
	}
	return false;
}

bool LocalListenHubMenuKey(int digit) {
	if (g_menuPage == kMenuPageLocalDebugCvars) {
		if (digit == 0) {
			MenuNavigate(kMenuPageLocalListen);
			EngClientCmd("play buttons/button11");
			return true;
		}
		if (!ListenDetectHost()) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		const LocalDebugMenuItem* item = LocalDebugMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case LocalDebugMenuAction::ToggleNoise: g_optLocalDebugNoise = !g_optLocalDebugNoise; break;
		case LocalDebugMenuAction::ToggleSpawnAreas: g_optLocalDebugSpawnAreas = !g_optLocalDebugSpawnAreas; break;
		case LocalDebugMenuAction::ToggleHitboxes: g_optLocalDebugHitboxes = !g_optLocalDebugHitboxes; break;
		case LocalDebugMenuAction::ToggleFootsteps: g_optLocalDebugFootsteps = g_optLocalDebugFootsteps ? 0 : 1; break;
		case LocalDebugMenuAction::ToggleInferno: g_optLocalDebugInferno = !g_optLocalDebugInferno; break;
		case LocalDebugMenuAction::ToggleChainsaw: g_optLocalDebugChainsaw = !g_optLocalDebugChainsaw; break;
		case LocalDebugMenuAction::ToggleMeleeSwing: g_optClientForceMeleeSwing = !g_optClientForceMeleeSwing; break;
		case LocalDebugMenuAction::ToggleShowSwings: g_optLocalDebugShowSwings = !g_optLocalDebugShowSwings; break;
		case LocalDebugMenuAction::ToggleExplosiveRadius: g_optLocalDebugExplosiveRadius = !g_optLocalDebugExplosiveRadius; break;
		case LocalDebugMenuAction::ToggleTongue: g_optLocalDebugTongue = !g_optLocalDebugTongue; break;
		case LocalDebugMenuAction::ToggleTankRock: g_optLocalDebugTankRock = !g_optLocalDebugTankRock; break;
		case LocalDebugMenuAction::ToggleVomit: g_optLocalDebugVomit = !g_optLocalDebugVomit; break;
		}
		ClientUxApplyForceCvars(true);
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageLocalListen) {
		if (digit == 0) {
			MenuNavigate(kMenuPageRoot, 2);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const auto* item = MenuRowAt(kLocalListenMenuItems, g_menuSub, digit);
		if (!item) return true;
		if (!ListenDetectHost()) {
			Log("menu: local options locked (not listen host)");
			EngClientCmd("play buttons/button10");
			return true;
		}
		switch (item->action) {
		case LocalListenMenuAction::CycleTick:
			g_optLocalTick = ListenCycleTick(g_optLocalTick);
			Log("menu: localTick=%d (map change)", g_optLocalTick);
			break;
		case LocalListenMenuAction::CycleNextbotRate:
			g_optLocalNb = MenuCycleWrap(g_optLocalNb, 0, 3);
			Log("menu: localNb=%d", g_optLocalNb);
			break;
		case LocalListenMenuAction::ToggleAllowZeroLerp:
			g_optLocalAllow0Lerp = !g_optLocalAllow0Lerp;
			Log("menu: localAllow0Lerp=%d", g_optLocalAllow0Lerp ? 1 : 0);
			break;
		case LocalListenMenuAction::CycleLerp:
			g_optLocalLerp = ListenCycleLerp(g_optLocalLerp);
			Log("menu: localLerp=%d", g_optLocalLerp);
			break;
		case LocalListenMenuAction::ToggleSoloIdle:
			g_optLocalIdleSolo = !g_optLocalIdleSolo;
			Log("menu: localIdleSolo=%d", g_optLocalIdleSolo ? 1 : 0);
			break;
		case LocalListenMenuAction::ToggleNoIdleDelay:
			g_optLocalIdleNoDelay = !g_optLocalIdleNoDelay;
			Log("menu: localIdleNoDelay=%d", g_optLocalIdleNoDelay ? 1 : 0);
			break;
		case LocalListenMenuAction::CycleAirAcceleration:
			g_optLocalAa = ListenCycleAa(g_optLocalAa);
			Log("menu: localAa=%d", g_optLocalAa);
			break;
		case LocalListenMenuAction::OpenCharacterSettings:
			MenuNavigate(kMenuPageLocalCharacterHub);
			EngClientCmd("play buttons/button14");
			return true;
		case LocalListenMenuAction::OpenDebugCvars:
			MenuNavigate(kMenuPageLocalDebugCvars);
			EngClientCmd("play buttons/button14");
			return true;
		case LocalListenMenuAction::OpenBugTool:
			MenuNavigate(kMenuPageLocalBug);
			EngClientCmd("play buttons/button14");
			return true;
		case LocalListenMenuAction::OpenListenDirector:
			MenuNavigate(kMenuPageLocalDirector);
			EngClientCmd("play buttons/button14");
			return true;
		case LocalListenMenuAction::ToggleNoDamageSlow:
			g_optLocalNoDamageSlow = !g_optLocalNoDamageSlow;
			break;
		case LocalListenMenuAction::ToggleNoFall:
			g_optLocalNoFall = !g_optLocalNoFall;
			ListenLocalOnNoFallMenuToggle();
			Log("menu: localNoFall=%d", g_optLocalNoFall ? 1 : 0);
			break;
		case LocalListenMenuAction::ToggleMeleeScriptTiming:
			g_optLocalMeleeScriptTiming = !g_optLocalMeleeScriptTiming;
			ListenLocalOnMeleeScriptMenuToggle(g_optLocalMeleeScriptTiming);
			Log("menu: localMeleeScriptTiming=%d", g_optLocalMeleeScriptTiming ? 1 : 0);
			break;
		case LocalListenMenuAction::TogglePausable:
			g_optLocalPausable = !g_optLocalPausable;
			Log("menu: localPausable=%d", g_optLocalPausable ? 1 : 0);
			break;
		case LocalListenMenuAction::ToggleBlockSmoker:
			g_optLocalBlockSmoker = !g_optLocalBlockSmoker;
			break;
		case LocalListenMenuAction::ToggleTongueDodge:
			TongueDodgeToggle();
			SaveSettings();
			EngClientCmd("play buttons/button14");
			return true;
		case LocalListenMenuAction::OpenMacros:
		case LocalListenMenuAction::OpenSlots:
			MenuNavigate(item->targetPage);
			EngClientCmd("play buttons/button14");
			return true;
		}
		ClampListenOpts();
		SaveSettings();
		ListenMarkDirty();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageLocalSlots) {
		if (digit == 0) {
			MenuNavigate(kMenuPageLocalListen);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const auto* item = MenuRowAt(kLocalSlotsMenuItems, g_menuSub, digit);
		if (!item) return true;
		if (!ListenDetectHost()) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		if (item->action == LocalSlotsMenuAction::Toggle)
			g_optLocalExpandedSlots = !g_optLocalExpandedSlots;
		else
			g_optLocalSlotCapacity = g_optLocalSlotCapacity == listen_slots::kDefaultExpandedCapacity
				? listen_slots::kExperimentalExpandedCapacity : listen_slots::kDefaultExpandedCapacity;
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageLocalBug) {
		if (digit == 0) {
			MenuNavigate(kMenuPageLocalListen);
			EngClientCmd("play buttons/button11");
			return true;
		}
		if (!ListenDetectHost()) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		const LocalBugMenuItem* item = MenuRowAt(kLocalBugMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case LocalBugMenuAction::Toggle:
			g_optLocalBug = !g_optLocalBug;
			break;
		case LocalBugMenuAction::ToggleBoxes:
			g_optLocalBugBox = !g_optLocalBugBox;
			break;
		case LocalBugMenuAction::Teleport:
			if (!LocalBugTeleport()) {
				EngClientCmd("play buttons/button10");
				return true;
			}
			EngClientCmd("play buttons/button14");
			return true;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageLocalDirector) {
		if (digit == 0) {
			MenuNavigate(kMenuPageLocalListen);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const LocalDirectorMenuItem* item = MenuRowAt(kLocalDirectorMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case LocalDirectorMenuAction::Toggle:
			if (!ListenDetectHost()) {
				EngClientCmd("play buttons/button10");
				return true;
			}
			g_optLocalDirector = !g_optLocalDirector;
			break;
		case LocalDirectorMenuAction::AdjustScale:
			return MenuSelectChoice(digit);
		case LocalDirectorMenuAction::ResetPosition:
			LocalDirectorResetPos();
			break;
		default:
			return true;
		}
		ClampLocalDirectorHud();
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageLocalCharacterHub) {
		if (digit == 0) {
			MenuNavigate(kMenuPageLocalListen);
			EngClientCmd("play buttons/button11");
			return true;
		}
		if (!ListenDetectHost()) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		const LocalCharacterHubMenuItem* item = MenuRowAt(kLocalCharacterHubMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case LocalCharacterHubMenuAction::ToggleCharChange: {
			const bool enabled = !g_optLocalCharChange;
			LocalPlaySetCharChangeEnabled(enabled, "char-menu");
			SaveSettings();
			EngClientCmd("play buttons/button14");
			return true;
		}
		case LocalCharacterHubMenuAction::OpenPick:
			if (g_optLocalCharChange) {
				MenuNavigate(kMenuPageLocalCharacterPick);
				EngClientCmd("play buttons/button14");
			} else {
				EngClientCmd("play buttons/button10");
			}
			return true;
		default:
			return true;
		}
	}
	if (g_menuPage == kMenuPageLocalCharacterPick) {
		if (digit == 0) {
			MenuNavigate(kMenuPageLocalCharacterHub);
			EngClientCmd("play buttons/button11");
			return true;
		}
		if (!ListenDetectHost() || !g_optLocalCharChange) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		if (digit >= 1 && digit <= 8) {
			LocalPlayMenuPickCharacter(digit);
			EngClientCmd("play buttons/button14");
		}
		return true;
	}
	return false;
}

void LocalListenMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	const int subN = MenuRowPages(kLocalListenMenuItems);
	const bool host = ListenDetectHost();
	const COLORREF lockCol = host ? ui.cText : RGB(255, 80, 80);
	swprintf_s(buf, 192, UiText(UiId::Text_26917579, L"本地服体验优化 (%d/%d)  v%s"), g_menuSub + 1, subN, SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, lockCol, host ? UiText(UiId::Text_5454e9d0, L"状态 【本地听服主机 - 可改】") : UiText(UiId::Text_97e432ea, L"状态 【未在本地主机 - 已锁定】"));
	if (g_menuSub == 0 || g_menuSub == subN - 1)
		ui.Line(68, ui.cHint, UiText(UiId::Text_1b3af06b, L"自己开的本地服可用（含大厅本地联机）。进别人的服会锁定。"));
	else
		ui.Line(68, ui.cHint, UiText(UiId::Text_1841999f, L"本地听服调试功能；专服无效。"));

	int y = 88;
	const int lh = MenuDesignLineH();
	{
		for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
			const auto* item = MenuRowAt(kLocalListenMenuItems, g_menuSub, digit);
			if (!item) break;
			switch (item->action) {
			case LocalListenMenuAction::CycleTick: {
				const wchar_t* tickName = UiText(UiId::Text_c495bc74, L"不改");
				if (g_optLocalTick == 30) tickName = L"30";
				else if (g_optLocalTick == 60) tickName = L"60";
				else if (g_optLocalTick == 100) tickName = L"100";
				else if (g_optLocalTick == 128) tickName = L"128";
				swprintf_s(buf, 192, UiText(UiId::LocalListenTickRow,L"[%d] Tick 【%s】"), digit, tickName);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				const int eng = ListenLocalEngineTickGuess();
				if (g_optLocalTick == 0)
					y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted,
						UiText(UiId::Text_2baeb012, L"    不改:完全不碰 tick/速率,可与本地插件共存.档位 不改/30/60/100/128"), MenuHintGap());
				else {
					if (eng != g_optLocalTick)
						swprintf_s(buf, 192, UiText(UiId::Text_4bd0450f, L"    目标 %d - 当前约 %d - 过关后生效"), g_optLocalTick, eng);
					else
						swprintf_s(buf, 192, UiText(UiId::Text_c4dfc6ff, L"    当前约 %d. 128 很吃 CPU"), eng);
					y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted, buf, MenuHintGap());
				}
				y = SurfWrapDesign(y, host ? RGB(255, 220, 80) : ui.cMuted,
					UiText(UiId::Text_3e171a69, L"    局内改完之后要加载一次才会生效"), MenuHintGap());
				break;
			}
			case LocalListenMenuAction::CycleNextbotRate:
				if (g_optLocalNb == 1)
					swprintf_s(buf, 192, UiText(UiId::Text_0f5c7dcd, L"[2] Nextbot刷新率 【0.066 省CPU】"));
				else if (g_optLocalNb == 2)
					swprintf_s(buf, 192, UiText(UiId::Text_e56dafb9, L"[2] Nextbot刷新率 【0.024 更猛】"));
				else if (g_optLocalNb == 3)
					swprintf_s(buf, 192, UiText(UiId::Text_e8698489, L"[2] Nextbot刷新率 【0.1】"));
				else
					swprintf_s(buf, 192, UiText(UiId::Text_bd38c99a, L"[2] Nextbot刷新率 【不改】"));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				break;
			case LocalListenMenuAction::ToggleAllowZeroLerp:
				swprintf_s(buf, 192, UiText(UiId::Text_d84f14b6, L"[3] 允许 0 lerp %s"), MenuOnOff(g_optLocalAllow0Lerp));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? MenuToggleStyle(g_optLocalAllow0Lerp) : ui.cMuted, buf); y += lh;
				break;
			case LocalListenMenuAction::CycleLerp:
				if (g_optLocalLerp < 0)
					swprintf_s(buf, 192, UiText(UiId::Text_c7859162, L"[4] Lerp 【不改】"));
				else
					swprintf_s(buf, 192, L"[%d] Lerp 【%dms】", digit, g_optLocalLerp);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				if (g_optLocalLerp == 0 && !g_optLocalAllow0Lerp)
					y = SurfWrapDesign(y, host ? RGB(255, 180, 80) : ui.cMuted,
						UiText(UiId::Text_33397679, L"    选 0 请先开上面的「允许 0 lerp」"), MenuHintGap());
				else
					y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted, UiText(UiId::Text_f18be0b6,
						L"    不改 / 0 / 24 / 40 / 60 / 100"), MenuHintGap());
				break;
			case LocalListenMenuAction::ToggleSoloIdle:
				swprintf_s(buf, 192, UiText(UiId::Text_a77d8b9b, L"[5] 单人也可闲置 %s"), MenuOnOff(g_optLocalIdleSolo));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? MenuToggleStyle(g_optLocalIdleSolo) : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted,
					UiText(UiId::Text_a1d63246, L"    移除闲置条件，并静音导演报错字符串"), MenuHintGap());
				break;
			case LocalListenMenuAction::ToggleNoIdleDelay:
				swprintf_s(buf, 192, UiText(UiId::Text_1ecb10ad, L"[6] 去掉闲置延迟 %s"), MenuOnOff(g_optLocalIdleNoDelay));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? MenuToggleStyle(g_optLocalIdleNoDelay) : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted,
					UiText(UiId::Text_cab808c2, L"    修复闲置响应延迟，按即闲置"), MenuHintGap());
				break;
			case LocalListenMenuAction::CycleAirAcceleration:
				if (g_optLocalAa == 100)
					swprintf_s(buf, 192, UiText(UiId::Text_528976c7, L"[7] 空中加速 【100】"));
				else if (g_optLocalAa == 400)
					swprintf_s(buf, 192, UiText(UiId::Text_00b15960, L"[7] 空中加速 【400】"));
				else if (g_optLocalAa == 1000)
					swprintf_s(buf, 192, UiText(UiId::Text_37fa1954, L"[7] 空中加速 【1000】"));
				else
					swprintf_s(buf, 192, UiText(UiId::Text_05366b44, L"[7] 空中加速 【原版 10】"));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted,
					UiText(UiId::Text_280c5e2a, L"    即sv_airaccelerate，影响空中转向速度"), MenuHintGap());
				break;
			case LocalListenMenuAction::OpenCharacterSettings:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::LocalCharacterEntry,
					L"[8] 人物切换设置 【进入设置】"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted,
					UiText(UiId::LocalCharacterEntryHint,
						L"    进入后可开关功能并选择人物。开启会预缓存八名角色模型，可能影响帧率；默认关闭。"),
					MenuHintGap());
				break;
			case LocalListenMenuAction::OpenDebugCvars:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::LocalDebugCvarEntry,
					L"[9] 有趣的调试 Cvar 【进入设置】"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? RGB(255, 220, 80) : ui.cMuted,
					UiText(UiId::Text_74807c51, L"    部分调试选项打开后可能降低帧率。"), MenuHintGap());
				break;
			case LocalListenMenuAction::OpenBugTool:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::LocalBugEntry,
					L"[1] 显示无敌Bug点 【进入设置】"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				break;
			case LocalListenMenuAction::OpenListenDirector:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::LocalListenDirectorEntry,
					L"[2] 完整导演 HUD 【进入设置】"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				break;
			case LocalListenMenuAction::ToggleNoFall:
				swprintf_s(buf, 192, UiText(UiId::LocalNoFall, L"[3] 去除跌落伤害 %s"), MenuOnOff(g_optLocalNoFall));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? MenuToggleStyle(g_optLocalNoFall) : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted, UiText(UiId::LocalNoFallHint,
					L"    仅本地服。打开后这一局的跌落伤害不再结算，远程服务器不受影响。"), MenuHintGap());
				break;
			case LocalListenMenuAction::ToggleNoDamageSlow:
				swprintf_s(buf, 192, UiText(UiId::LocalNoDamageSlow, L"[4] 受击不减速 %s"), MenuOnOff(g_optLocalNoDamageSlow));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? MenuToggleStyle(g_optLocalNoDamageSlow) : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted, UiText(UiId::LocalNoDamageSlowHint,
					L"    本地服全体生还者被感染者击中时不减速。仍会受伤，保留残血跛行、被控和击退。"), MenuHintGap());
				break;
			case LocalListenMenuAction::ToggleMeleeScriptTiming:
				swprintf_s(buf, 192, UiText(UiId::LocalMeleeScriptTiming,
					L"[5] 近战攻速与动画长度解耦 %s"), MenuOnOff(g_optLocalMeleeScriptTiming));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? MenuToggleStyle(g_optLocalMeleeScriptTiming) : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted, UiText(UiId::LocalMeleeScriptTimingHint,
					L"    仅本地服：过长的左键挥砍冷却按原版上限修正，不加速动画；专服不受影响。"),
					MenuHintGap());
				break;
			case LocalListenMenuAction::TogglePausable:
				swprintf_s(buf, 192, UiText(UiId::LocalPausable,
					L"[6] 允许本地服无条件暂停游戏 %s"), MenuOnOff(g_optLocalPausable));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? MenuToggleStyle(g_optLocalPausable) : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted, UiText(UiId::LocalPausableHint,
					L"    仅本地服主机。打开后 ESC 像官方单人一样冻结整局，覆盖 map 建图、大厅本地开房与本地多人联机；连进来的朋友也会一起停。默认关。进别人的服无效。"),
					MenuHintGap());
				break;
			case LocalListenMenuAction::ToggleBlockSmoker:
				swprintf_s(buf, _countof(buf), UiText(UiId::LocalBlockSmoker,
					L"[8] 删除 Smoker %s"), MenuOnOff(g_optLocalBlockSmoker));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? MenuToggleStyle(g_optLocalBlockSmoker) : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted, UiText(UiId::LocalBlockSmokerHint,
					L"仅本地战役、写实、生存模式；下次载图生效。不影响对抗。"), MenuHintGap());
				break;
			case LocalListenMenuAction::OpenMacros:
				wcscpy_s(buf, UiText(UiId::MacroEntry, L"[9] 智能按键宏 【进入设置】"));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				break;
			case LocalListenMenuAction::ToggleTongueDodge:
				swprintf_s(buf, UiText(UiId::TongueDodgeRow, L"[1] 自动躲舌 %s"), MenuOnOff(TongueDodgeEnabled()));
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? MenuToggleStyle(TongueDodgeEnabled()) : ui.cMuted, buf); y += lh;
				y = SurfWrapDesign(y, ui.cHint, UiText(UiId::TongueDodgeHint,
					L"    预计即将被拉时自动闲置再接管。手持利器近战或电锯时不触发。需服务器允许闲置。"), MenuHintGap());
				break;
			case LocalListenMenuAction::OpenSlots:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::LocalSlotsEntry,
					L"[7] 玩家槽位数量 【进入设置】"), _TRUNCATE);
				MenuRenumberItem(buf, _countof(buf), digit);
				ui.Line(y, host ? ui.cText : ui.cMuted, buf); y += lh;
				break;
			default:
				buf[0] = L'\0';
				break;
			}
		}
	}

	ui.Footer();
	ui.PageNav(subN);
}

void LocalBugMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	const bool host = ListenDetectHost();
	swprintf_s(buf, 192, UiText(UiId::LocalBugPageTitle, L"显示无敌Bug点  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, host ? ui.cText : RGB(255, 80, 80),
		host ? UiText(UiId::Text_5454e9d0, L"状态 【本地听服主机 - 可改】") : UiText(UiId::Text_97e432ea, L"状态 【未在本地主机 - 已锁定】"));
	int y = 72;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kLocalBugMenuItems, g_menuSub); i < MenuRowEnd(kLocalBugMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle row = host ? ui.cText : ui.cMuted;
		switch (kLocalBugMenuItems[i].action) {
		case LocalBugMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::LocalBugToggle, L"[1] 显示无敌Bug点 %s"), MenuOnOff(g_optLocalBug));
			row = host ? MenuToggleStyle(g_optLocalBug) : ui.cMuted;
			break;
		case LocalBugMenuAction::ToggleBoxes:
			swprintf_s(buf, 192, UiText(UiId::LocalBugBoxes, L"[2] 粉框 %s"), MenuOnOff(g_optLocalBugBox));
			row = host ? MenuToggleStyle(g_optLocalBug && g_optLocalBugBox) : ui.cMuted;
			break;
		case LocalBugMenuAction::Teleport:
			wcsncpy_s(buf, UiText(UiId::LocalBugTeleport, L"[3] 传送到最近无敌Bug点（仅本地服）"), _TRUNCATE);
			break;
		default:
			buf[0] = 0;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, row, buf);
		y += lh;
	}
	const wchar_t* bugStatus = skeeto_nav::BugStatus();
	if (bugStatus && bugStatus[0])
		y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted, bugStatus, MenuHintGap());
	ui.Footer();
}

void LocalSlotsMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	const bool host = ListenDetectHost();
	ui.Line(10, ui.cTitle, UiText(UiId::LocalSlotsTitle, L"玩家槽位数量"));
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kLocalSlotsMenuItems, g_menuSub); i < MenuRowEnd(kLocalSlotsMenuItems, g_menuSub); ++i) {
		const auto& item = kLocalSlotsMenuItems[i];
		const wchar_t* label = UiText(item.labelId, item.label);
		const bool toggle = item.action == LocalSlotsMenuAction::Toggle;
		if (toggle)
			swprintf_s(buf, _countof(buf), label, MenuOnOff(g_optLocalExpandedSlots));
		else
			swprintf_s(buf, _countof(buf), label, g_optLocalSlotCapacity);
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, host ? (toggle ? MenuToggleStyle(g_optLocalExpandedSlots) : ui.cText) : ui.cMuted, buf);
		y += lh;
	}
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::LocalSlotsHint,
		L"仅本地服。新开本地服后生效，不增加大厅人数。"), MenuHintGap());
	SurfWrapDesign(y, RGB(255, 80, 80), UiText(UiId::LocalSlotsRisk,
		L"31 槽为默认。32 槽可能导致游戏崩溃。"), MenuHintGap());
	ui.Footer();
}

void LocalDirectorMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	const bool host = ListenDetectHost();
	swprintf_s(buf, 192, UiText(UiId::LocalDirectorPageTitle, L"完整导演 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, host ? ui.cText : RGB(255, 80, 80),
		host ? UiText(UiId::Text_5454e9d0, L"状态 【本地听服主机 - 可改】") : UiText(UiId::Text_97e432ea, L"状态 【未在本地主机 - 已锁定】"));
	int y = 72;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kLocalDirectorMenuItems, g_menuSub); i < MenuRowEnd(kLocalDirectorMenuItems, g_menuSub); ++i) {
		MenuRowStyle row = host ? ui.cText : ui.cMuted;
		switch (kLocalDirectorMenuItems[i].action) {
		case LocalDirectorMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::LocalDirectorToggle, L"[1] 听服导演面板 %s"), MenuOnOff(g_optLocalDirector));
			row = host ? MenuToggleStyle(g_optLocalDirector) : ui.cMuted;
			break;
		case LocalDirectorMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::LocalDirectorScale, L"[2] 整体 【%d%%】  - / + 调节    字号 【%d】  Shift+ - / +"),
				g_localDirectorScale, g_localDirectorFont);
			row = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case LocalDirectorMenuAction::ResetPosition:
			wcsncpy_s(buf, UiText(UiId::LocalDirectorReset, L"[3] 复位位置（右上）"), _TRUNCATE);
			break;
		default:
			buf[0] = 0;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, row, buf);
		y += lh;
		if (kLocalDirectorMenuItems[i].action == LocalDirectorMenuAction::AdjustScale)
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::LocalDirectorMoveHint, L"    方向键挪位置，按住连移，Shift 大步。打开本页时用示例行预览。"), MenuHintGap());
	}
	y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted, UiText(UiId::LocalDirectorToggleHint,
		L"    只在自己开的本地服显示。放松阶段里，倒计时和路程谁先到谁结束；路程走完后倒计时不再显示。锁定是导演暂时不换节奏。"), MenuHintGap());
	ui.Footer();
}

void LocalDebugCvarsMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	const bool host = ListenDetectHost();
	const int subN = LocalDebugMenuPageCount();
	swprintf_s(buf, 192, UiText(UiId::Text_31ce7cfe, L"有趣的调试 Cvar (%d/%d)  v%s"), g_menuSub + 1, subN, SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, host ? ui.cHint : RGB(255, 80, 80),
		host ? UiText(UiId::Text_f58e87a6, L"仅本地服生效；关闭后恢复启用前的值。") : UiText(UiId::Text_4edadd9f, L"未在本地主机，所有项目已锁定。"));
	int y = 82;
	const int lh = MenuDesignLineH();
	auto debugLine = [&](int row, bool on) {
		const LocalDebugMenuItem* item = LocalDebugMenuItemAt(g_menuSub, row);
		if (!item) return;
		if (item->action == LocalDebugMenuAction::ToggleFootsteps) {
			if (g_optLocalDebugFootsteps > 0)
				swprintf_s(buf, 192, UiText(item->labelId, item->label),
					g_optLocalDebugFootsteps == 1 ? UiText(UiId::Text_d7878eec, L"客户端") :
					(g_optLocalDebugFootsteps == 2 ? UiText(UiId::Text_4d061b47, L"服务器") : UiText(UiId::Text_966ad0c5, L"双端都显示")));
			else
				wcsncpy_s(buf, _countof(buf), UiText(item->disabledLabelId, item->disabledLabel), _TRUNCATE);
			MenuRenumberItem(buf, _countof(buf), row);
		} else {
			swprintf_s(buf, 192, L"[%d] %s %s", row, UiText(item->labelId, item->label), MenuOnOff(on));
		}
		ui.Line(y, host ? MenuToggleStyle(on) : ui.cMuted, buf); y += lh;
	};
	if (g_menuSub == 0) {
		debugLine(1, g_optLocalDebugNoise);
		debugLine(2, g_optLocalDebugSpawnAreas);
		debugLine(3, g_optLocalDebugHitboxes);
		ui.Line(y, host ? ui.cHint : ui.cMuted, UiText(UiId::Text_2f046268, L"    先把准星对着实体，再按下此选项")); y += lh;
		debugLine(4, g_optLocalDebugFootsteps > 0);
		ui.Line(y, host ? ui.cAdjust : ui.cMuted, UiText(UiId::Text_0949d1b9, L"    按 [4] 开关；按 - / + 切换客户端 / 服务器 / 双端")); y += lh;
		debugLine(5, g_optLocalDebugInferno);
		debugLine(6, g_optLocalDebugChainsaw);
		debugLine(7, g_optClientForceMeleeSwing);
		debugLine(8, g_optLocalDebugShowSwings);
		debugLine(9, g_optLocalDebugExplosiveRadius);
	} else {
		debugLine(1, g_optLocalDebugTongue);
		debugLine(2, g_optLocalDebugTankRock);
		debugLine(3, g_optLocalDebugVomit);
	}
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	if (!g_menuLayoutDry) {
		const int pageCount = LocalDebugMenuPageCount();
		const wchar_t* tip = g_menuSub <= 0 ? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）")
			: g_menuSub >= pageCount - 1 ? UiText(UiId::Text_465c2dbc, L"← 上一页（←键）")
			: UiText(UiId::Text_240b755c, L"←/→ 翻页（方向键）");
		SurfTextAt(g_menuFont, MenuSx(14),
			MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH()),
			RGB(255, 56, 56), tip);
	}
	ui.Footer();
}

void LocalCharacterHubMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::LocalCharacterPageTitle, L"人物切换设置  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	const bool host = ListenDetectHost();
	const bool ok = host && g_optLocalCharChange;
	int y = 48;
	const int lh = MenuDesignLineH();
	ui.Line(y, ok ? ui.cText : RGB(255, 80, 80),
		!host ? UiText(UiId::Text_97e432ea, L"状态 【未在本地主机 - 已锁定】")
		: (g_optLocalCharChange ? UiText(UiId::Text_8cc35b35, L"状态 【可换】") : UiText(UiId::Text_a902878d, L"状态 【功能未开】")));
	y += lh;
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_e2b43d12, L"需在生还者队。一代/二代图都会预缓存全套模型。"), MenuHintGap());
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_98ae4020, L"控制台：skeeto_character 人物英文名；支持单字母缩写。"), MenuHintGap());
	y += 2;
	for (int i = MenuRowBegin(kLocalCharacterHubMenuItems, g_menuSub); i < MenuRowEnd(kLocalCharacterHubMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kLocalCharacterHubMenuItems[i].action) {
		case LocalCharacterHubMenuAction::ToggleCharChange:
			swprintf_s(buf, 192, UiText(UiId::LocalCharacterToggleRow, L"[1] 人物切换功能 %s"), MenuOnOff(g_optLocalCharChange));
			rowColor = host ? MenuToggleStyle(g_optLocalCharChange) : ui.cMuted;
			break;
		case LocalCharacterHubMenuAction::OpenPick:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::LocalCharacterPickEntry, L"[2] 选择人物 【进入设置】"), _TRUNCATE);
			rowColor = ok ? ui.cText : ui.cMuted;
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
		if (kLocalCharacterHubMenuItems[i].action == LocalCharacterHubMenuAction::ToggleCharChange) {
			y = SurfWrapDesign(y, host ? ui.cHint : ui.cMuted,
				UiText(UiId::LocalCharacterToggleHint,
					L"    开启后预缓存八名角色模型，可能影响帧率；默认关闭。控制台：skeeto_character_change 1/0"), MenuHintGap());
		} else if (kLocalCharacterHubMenuItems[i].action == LocalCharacterHubMenuAction::OpenPick) {
			y = SurfWrapDesign(y, ok ? ui.cHint : ui.cMuted,
				ok ? UiText(UiId::LocalCharacterPickHint, L"    进入后选择 Nick、Rochelle、Coach、Ellis、Bill、Zoey、Francis 或 Louis。")
					: UiText(UiId::LocalCharacterPickLockedHint, L"    请先在本地主机开启人物切换功能。"), MenuHintGap());
		}
	}
	y = SurfWrapDesign(y, ui.cHint,
		UiText(UiId::Text_ff493cdf, L"聊天框：!csm 打开本页；!n !r !c !e !b !z !f !l 直接换对应人物。"), MenuHintGap());
	y = SurfWrapDesign(y, RGB(255, 220, 80),
		UiText(UiId::Text_aa439ead, L"聊天指令会作为普通聊天消息发出；功能关闭或不在本地服时不会执行。"), MenuHintGap());
	ui.Footer();
}

void LocalCharacterPickMenuPaint(MenuPagePaint& ui) {
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::LocalCharacterPickPageTitle, L"选择人物  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	const bool ok = ListenDetectHost() && g_optLocalCharChange;
	ui.Line(48, ok ? ui.cHint : RGB(255, 80, 80),
		ok ? UiText(UiId::LocalCharacterPickHint, L"选择一个生还者人物。")
			: UiText(UiId::LocalCharacterPickLockedHint, L"请先在本地主机开启人物切换功能。"));
	static constexpr UiTextList<8> kNames = {{
	{UiId::Text_85d71413, L"[1] Nick 尼克"},
	{UiId::Text_fe94564c, L"[2] Rochelle 黑妹"},
	{UiId::Text_ee831b2a, L"[3] Coach 教练"},
	{UiId::Text_2a213154, L"[4] Ellis 艾利斯"},
	{UiId::Text_42e8ed46, L"[5] Bill 比尔"},
	{UiId::Text_e2904f2d, L"[6] Zoey 佐伊"},
	{UiId::Text_9b0f765a, L"[7] Francis 弗朗西斯"},
	{UiId::Text_4147146c, L"[8] Louis 路易斯"}
	}};
	int y = 78;
	for (int i = 0; i < 8; ++i) {
		ui.Line(y, ok ? ui.cText : ui.cMuted, kNames[i]);
		y += MenuDesignLineH() + 4;
	}
	ui.Footer();
}
