#include "menu/pages/skeeto_client_convenience_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "settings/skeeto_clientux_settings.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "settings/skeeto_perf_guard_settings.h"
#include "clientux/system/skeeto_idle_flashlight.h"
#include "clientux/system/skeeto_cfg_override_impl.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "clientux/system/skeeto_bot_names.h"
#include "settings/skeeto_client_visual_settings.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "hud/satellite/skeeto_memory_hud.h"

bool ClientConvenienceMenuKey(int digit) {
	if (g_menuPage != kMenuPageClientConvenience) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageRoot, 1);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ClientConvenienceMenuItem* item = ClientConvenienceMenuItemAt(g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ClientConvenienceMenuAction::OpenBotNames:
		MenuNavigate(kMenuPageBotNames);
		BotNameDismissMenuStatus();
		EngClientCmd("play buttons/button14");
		return true;
	case ClientConvenienceMenuAction::ToggleIdleFlashlight:
		IdleFlashlightToggle();
		Log("menu: clientIdleFlashlight=%d", g_idleRecovery.flashlight ? 1 : 0);
		break;
	case ClientConvenienceMenuAction::ToggleIdleViewRestore:
		IdleViewRestoreToggle();
		Log("menu: clientIdleViewRestore=%d", g_idleRecovery.view ? 1 : 0);
		break;
	case ClientConvenienceMenuAction::ToggleIdlePersonRestore:
		IdlePersonRestoreToggle();
		break;
	case ClientConvenienceMenuAction::ToggleIdleWeaponRestore:
		IdleWepRestoreToggle();
		Log("menu: clientIdleWepRestore=%d", g_idleRecovery.weapon ? 1 : 0);
		break;
	case ClientConvenienceMenuAction::ToggleAutoClearDatacache:
		MemoryHudToggleAutoClear();
		Log("menu: clientAutoClearDatacache=%d", g_optClientAutoClearDatacache ? 1 : 0);
		break;
	case ClientConvenienceMenuAction::ClearDatacacheNow:
		MemoryHudRequestManualClear();
		EngClientCmd("play buttons/button14");
		return true;
	case ClientConvenienceMenuAction::OpenCfgOverride:
		MenuNavigate(kMenuPageCfgOverride);
		CfgOvLoadPreviewIfNeeded();
		EngClientCmd("play buttons/button14");
		return true;
	case ClientConvenienceMenuAction::OpenSilentSi:
		MenuNavigate(kMenuPageSilentSi);
		EngClientCmd("play buttons/button14");
		return true;
	case ClientConvenienceMenuAction::OpenWModelScale:
		MenuNavigate(kMenuPageWModelScale);
		EngClientCmd("play buttons/button14");
		return true;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool ForceCvarMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageForceCvar) return false;
	if (g_menuSub != 0) return false;
g_clientFlashlightBrightnessQ += direction;
	if (g_clientFlashlightBrightnessQ < 0) g_clientFlashlightBrightnessQ = 0;
	if (g_clientFlashlightBrightnessQ > 12) g_clientFlashlightBrightnessQ = 12;
	ClientUxApplyForceCvars(true);
	SaveSettings();
	Log("menu: flashlightBrightness=%.2f", (double)g_clientFlashlightBrightnessQ * 0.25);
	EngClientCmd("play buttons/button14");
	return true;
}

bool ForceCvarMenuKey(int digit) {
	if (g_menuPage != kMenuPageForceCvar) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageCombatVisual);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ForceCvarMenuItem* item = ForceCvarMenuItemAt(g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case ForceCvarMenuAction::ToggleNoGroundCorpses:
		g_optClientNoGroundCorpses = !g_optClientNoGroundCorpses;
		ClientUxApplyNoCorpseCvars(true);
		break;
	case ForceCvarMenuAction::ToggleDirectorHud:
		g_optClientDirectorHud = !g_optClientDirectorHud;
		ClientUxApplyDirectorHud(true);
		break;
	case ForceCvarMenuAction::ToggleFog:
		g_optClientForceFog = !g_optClientForceFog;
		ClientUxApplyForceCvars(true);
		break;
	case ForceCvarMenuAction::ToggleFarZ:
		g_optClientForceFarZ = !g_optClientForceFarZ;
		ClientUxApplyForceCvars(true);
		break;
	case ForceCvarMenuAction::ToggleFlashlight:
		g_optClientForceFlashlight = !g_optClientForceFlashlight;
		ClientUxApplyForceCvars(true);
		break;
	case ForceCvarMenuAction::ResetFlashlightBrightness:
		g_clientFlashlightBrightnessQ = 1;
		ClientUxApplyForceCvars(true);
		break;
	case ForceCvarMenuAction::ToggleNoModelDecals:
		g_optClientNoModelDecals = !g_optClientNoModelDecals;
		ClientUxApplyForceCvars(true);
		break;
	case ForceCvarMenuAction::OpenColorCorrection:
		MenuNavigate(kMenuPageColorCorrection);
		EngClientCmd("play buttons/button14");
		return true;
	case ForceCvarMenuAction::ToggleWeather:
		g_optClientDisableWeather = !g_optClientDisableWeather;
		ClientUxApplyForceCvars(true);
		break;
	case ForceCvarMenuAction::ToggleFullbright:
		g_optClientFullbright = !g_optClientFullbright;
		ClientUxApplyForceCvars(true);
		break;
	default:
		return true;
	}
	SaveSettings();
	Log("menu: forceCvar director=%d fog=%d farz=%d meleeSwing=%d flashlight=%d noModelDecals=%d weather=%d fullbright=%d",
		g_optClientDirectorHud ? 1 : 0, g_optClientForceFog ? 1 : 0,
		g_optClientForceFarZ ? 1 : 0, g_optClientForceMeleeSwing ? 1 : 0,
		g_optClientForceFlashlight ? 1 : 0, g_optClientNoModelDecals ? 1 : 0,
		g_optClientDisableWeather ? 1 : 0, g_optClientFullbright ? 1 : 0);
	EngClientCmd("play buttons/button14");
	return true;
}

static WModelScaleMenuAction g_wmsSelection = WModelScaleMenuAction::ToggleEnabled;

static float* WModelScaleSelectedValue() {
	switch (g_wmsSelection) {
	case WModelScaleMenuAction::Si: return &g_optWModelScaleSi;
	case WModelScaleMenuAction::Common: return &g_optWModelScaleCommon;
	default: return nullptr;
	}
}

bool WModelScaleMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageWModelScale) return false;
	float* value = WModelScaleSelectedValue();
	if (!value) return true;
	const float next = WModelScaleClamp(*value + (float)direction * 0.10f);
	if (next == *value) return true;
	*value = next;
	SaveSettings();
	return true;
}

bool WModelScaleMenuKey(int digit) {
	if (g_menuPage != kMenuPageWModelScale) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageClientConvenience, 1);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const WModelScaleMenuItem* item = WModelScaleMenuItemAt(g_menuSub, digit);
	if (!item) return true;
	bool persist = true;  // picking the -/+ row changes nothing
	switch (item->action) {
	case WModelScaleMenuAction::ToggleEnabled:
		g_optWModelScale = !g_optWModelScale;
		g_wmsSelection = item->action;
		Log("menu: wmodel_scale=%d", g_optWModelScale ? 1 : 0);
		break;
	case WModelScaleMenuAction::Si:
	case WModelScaleMenuAction::Common:
		g_wmsSelection = item->action;
		persist = false;
		break;
	default:
		return true;
	}
	if (persist) SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

void ClientConvenienceMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageClientConvenience) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::ClientConvenienceTitle, L"缺陷修复与功能便利  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, ui.cHint, UiText(UiId::ClientConvenienceHint, L"本页功能在客户端运行，不修改服务器设置。"));
	int y = 82;
	const int lh = MenuDesignLineH();
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const ClientConvenienceMenuItem* item = ClientConvenienceMenuItemAt(g_menuSub, digit);
		if (!item) break;
		bool toggle = false;
		bool enabled = false;
		switch (item->action) {
		case ClientConvenienceMenuAction::OpenBotNames:
		case ClientConvenienceMenuAction::ClearDatacacheNow:
			wcsncpy_s(buf, _countof(buf), UiText(item->labelId, item->label), _TRUNCATE);
			break;
		case ClientConvenienceMenuAction::ToggleIdleFlashlight:
			toggle = true;
			enabled = g_idleRecovery.flashlight;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ClientConvenienceMenuAction::ToggleIdleViewRestore:
			toggle = true;
			enabled = g_idleRecovery.view;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ClientConvenienceMenuAction::ToggleIdlePersonRestore:
			toggle = true;
			enabled = g_idleRecovery.person;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ClientConvenienceMenuAction::ToggleIdleWeaponRestore:
			toggle = true;
			enabled = g_idleRecovery.weapon;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ClientConvenienceMenuAction::ToggleAutoClearDatacache:
			toggle = true;
			enabled = g_optClientAutoClearDatacache;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ClientConvenienceMenuAction::OpenCfgOverride:
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(g_cfgOverride.enabled));
			break;
		case ClientConvenienceMenuAction::OpenSilentSi:
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(g_silentSiSettings.enabled));
			break;
		case ClientConvenienceMenuAction::OpenWModelScale:
			wcsncpy_s(buf, _countof(buf), UiText(item->labelId, item->label), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, toggle ? MenuToggleStyle(enabled) : ui.cText, buf);
		y += lh;
		switch (item->action) {
		case ClientConvenienceMenuAction::ToggleIdleFlashlight:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_83a401d1,
			        L"    闲置（暂离或超时）后由电脑玩家接手。接管回来时，把你自己的手电恢复成闲置前的开关状态。"),
			    MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_a7d8f567,
			        L"    若闲置前你没有开手电，闲置期间会把手电亮度压到 0，让人机的手电也看不见，接管后立刻还原。"),
			    MenuHintGap());
			y = SurfWrapDesign(y, RGB(255, 220, 80),
			    UiText(UiId::Text_2d2b9054, L"    这里只同步本机手电状态与亮度，不改变服务器内人机的行为。"),
			    MenuHintGap());
			break;
		case ClientConvenienceMenuAction::ToggleIdleViewRestore:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_c9651930,
			        L"    接管后将第一人称视角恢复到进入闲置前的朝向；不改变闲置期间人机行为。"),
			    MenuHintGap());
			y = SurfWrapDesign(y, RGB(255, 220, 80),
			    UiText(UiId::Text_ceb1cc64, L"    服务器人机增强的 ConVar 可能导致此功能失效，这只能由服主修复。"),
			    MenuHintGap());
			break;
		case ClientConvenienceMenuAction::ToggleIdlePersonRestore:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::IdlePersonRestoreHint,
			        L"    记住闲置前的第一 / 第三人称，重新接管自己的人物后恢复一次；不改变闲置期间的观战视角。"),
			    MenuHintGap());
			break;
		case ClientConvenienceMenuAction::ToggleIdleWeaponRestore:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_63e8d6a2,
			        L"    接管后把手持武器恢复成闲置前的槽位：闲置前用主武器就切回主武器，用副武器就切回副武器。"),
			    MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_612528b5, L"    不改变闲置期间人机的行为；只在你重新接管时切一次。"),
			    MenuHintGap());
			break;
		case ClientConvenienceMenuAction::ToggleAutoClearDatacache:
			y = SurfWrapDesign(y, RGB(255, 220, 80),
			    UiText(UiId::Text_8a849dbe,
			        L"    独立监测，不要求开启内存显示 HUD。可用虚拟内存低于 300MB 或 datacache 达到当前上限的 90% 时清理未锁定缓存；可能短暂卡顿，至少间隔 10 分钟。手动指令：skeeto_clear_datacache。"),
			    MenuHintGap());
			break;
		case ClientConvenienceMenuAction::OpenCfgOverride:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_0aae4096,
			        L"    把 cfg 放到 left4dead2/cfg/，文件名必须以 skeeto_ 开头（如 skeeto_preset1.cfg），格式与原版 cfg 相同。"),
			    MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_2f36c54d,
			        L"    相对 autoexec.cfg：启动只跑一次；这里每个新章节再 exec 当前那一套，局内可切换或绑定 skt_cfg_next。"),
			    MenuHintGap());
			break;
		case ClientConvenienceMenuAction::OpenSilentSi:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_a0cf0fea, L"    特感出生补声与可选的近距离补声设置。"), MenuHintGap());
			break;
		case ClientConvenienceMenuAction::OpenWModelScale:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::WModelScaleHint,
			        L"    只调节特感与普感的第三人称 W 模大小；不含生还者，也不改碰撞。与持枪 V 模无关。1.00 为原大小。"),
			    MenuHintGap());
			break;
		case ClientConvenienceMenuAction::OpenBotNames:
		case ClientConvenienceMenuAction::ClearDatacacheNow:
			break;
		default:
			break;
		}
	}
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	ui.Footer();
	ui.PageNav(MenuPageSubCount(g_menuPage));
}

void ForceCvarMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageForceCvar) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::Text_3cdb5225, L"强制 Cvar 修改  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, ui.cHint,
	    UiText(UiId::Text_d906d9dd, L"仅写入客户端 Cvar；关闭后恢复启用前的值。过关时会重新应用已开启项目。"));
	int y = 82;
	const int lh = MenuDesignLineH();
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const ForceCvarMenuItem* item = ForceCvarMenuItemAt(g_menuSub, digit);
		if (!item) break;
		bool toggle = false;
		bool enabled = false;
		MenuRowStyle rowColor = ui.cText;
		switch (item->action) {
		case ForceCvarMenuAction::ToggleNoGroundCorpses:
			toggle = true;
			enabled = g_optClientNoGroundCorpses;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ForceCvarMenuAction::ToggleDirectorHud:
			toggle = true;
			enabled = g_optClientDirectorHud;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ForceCvarMenuAction::ToggleFog:
			toggle = true;
			enabled = g_optClientForceFog;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ForceCvarMenuAction::ToggleFarZ:
			toggle = true;
			enabled = g_optClientForceFarZ;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ForceCvarMenuAction::ToggleFlashlight:
			toggle = true;
			enabled = g_optClientForceFlashlight;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ForceCvarMenuAction::ResetFlashlightBrightness:
			swprintf_s(buf, 192, UiText(item->labelId, item->label), (double)g_clientFlashlightBrightnessQ * 0.25);
			rowColor = MenuAdjustLabel(buf, _countof(buf), false, ui.cAdjust);
			break;
		case ForceCvarMenuAction::ToggleNoModelDecals:
			toggle = true;
			enabled = g_optClientNoModelDecals;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ForceCvarMenuAction::OpenColorCorrection:
			wcsncpy_s(buf, _countof(buf), UiText(item->labelId, item->label), _TRUNCATE);
			break;
		case ForceCvarMenuAction::ToggleWeather:
			toggle = true;
			enabled = g_optClientDisableWeather;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		case ForceCvarMenuAction::ToggleFullbright:
			toggle = true;
			enabled = g_optClientFullbright;
			swprintf_s(buf, 192, UiText(item->labelId, item->label), MenuOnOff(enabled));
			break;
		default:
			buf[0] = L'\0';
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, toggle ? MenuToggleStyle(enabled) : rowColor, buf);
		y += lh;
		y = SurfWrapDesign(y,
		    item->action == ForceCvarMenuAction::ResetFlashlightBrightness ? ui.cAdjust : ui.cHint,
		    UiText(item->hintId, item->hint), MenuHintGap());
	}
	ui.Footer();
	ui.PageNav(MenuPageSubCount(g_menuPage));
}

void WModelScaleMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageWModelScale) return;
	wchar_t buf[192]{};

	ui.Line(10, ui.cTitle, UiText(UiId::WModelScaleTitle, L"W模缩放"));
	ui.Rule();
	int y = 52;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::WModelScaleHint,
	        L"    只调节特感与普感的第三人称 W 模大小；不含生还者，也不改碰撞。与持枪 V 模无关。1.00 为原大小。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, RGB(255, 220, 80),
	    UiText(UiId::WModelScaleHostHint,
	        L"    普感与 AI 特感：骨骼构建时等比缩放（字段保持 1，避免模组局部拉伸）。玩家特感：写客户端 m_flModelScale + RecvProxy。不碰 V 模、生还者与碰撞盒。"),
	    MenuHintGap());
	y += 6;
	for (int i = MenuRowBegin(kWModelScaleMenuItems, g_menuSub); i < MenuRowEnd(kWModelScaleMenuItems, g_menuSub);
	    ++i) {
		const WModelScaleMenuItem& item = kWModelScaleMenuItems[i];
		const int digit = MenuRowDigit(i);
		MenuRowStyle color = ui.cText;
		switch (item.action) {
		case WModelScaleMenuAction::ToggleEnabled:
			swprintf_s(buf, 192, UiText(item.labelId, item.label), MenuOnOff(g_optWModelScale));
			color = MenuToggleStyle(g_optWModelScale);
			break;
		case WModelScaleMenuAction::Si:
			swprintf_s(buf, 192, UiText(item.labelId, item.label), g_optWModelScaleSi);
			color = MenuShortcutMark(buf, _countof(buf), g_wmsSelection == item.action, ui.cAdjust);
			break;
		case WModelScaleMenuAction::Common:
			swprintf_s(buf, 192, UiText(item.labelId, item.label), g_optWModelScaleCommon);
			color = MenuShortcutMark(buf, _countof(buf), g_wmsSelection == item.action, ui.cAdjust);
			break;
		default:
			buf[0] = L'\0';
			color = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, color, buf);
		y += lh;
	}
	ui.Footer();
}
