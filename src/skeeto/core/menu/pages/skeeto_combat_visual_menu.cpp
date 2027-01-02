#include "menu/pages/skeeto_combat_visual_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "settings/skeeto_listen_local_settings.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/satellite/skeeto_hud.h"
#include "skeeto_version.generated.h"
#include "clientux/system/skeeto_spotlight.h"
#include "settings/skeeto_scan_outline_settings.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "view/skeeto_explosion_flash.h"
#include "view/skeeto_scene_view.h"
#include "settings/skeeto_client_visual_settings.h"
#include "clientux/scan/skeeto_clientux_scan.h"
#include "hud/team/skeeto_team_world_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "view/skeeto_freecam.h"
#include "view/skeeto_freecam_fpb.h"
#include "menu/pages/skeeto_interact_scan_menu.h"

bool ExplosionFlashKey(int digit) {
    if (g_menuPage != kMenuPageExplosionFlash) return false;
    if (!digit) {
        MenuNavigate(kMenuPageCombatVisual, 1);
        EngClientCmd("play buttons/button11");
        return true;
    }
    if (!MenuRowAt(kExplosionFlashMenuItems, g_menuSub, digit)) return true;
    return MenuSelectChoice(digit);
}

bool ExplosionFlashAdjust(int direction) {
    if (g_menuPage != kMenuPageExplosionFlash) return false;
    const int digit = MenuChoiceDigit();
    const auto* item = MenuRowAt(kExplosionFlashMenuItems, g_menuSub, digit);
    if (!item) return true;
    int& value = g_sceneView.flash[item->source];
    const int next = ClampAdd(value, direction * 5, 0, 100);
    if (next != value) {
        value = next;
        SaveSettings();
        EngClientCmd("play buttons/button14");
    }
    return true;
}

bool CombatVisualMenuKey(int digit) {
	if (g_menuPage != kMenuPageCombatVisual) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const CombatVisualMenuItem* item = CombatVisualMenuItemAt(g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case CombatVisualMenuAction::ToggleNoCorpseSi:
	case CombatVisualMenuAction::ToggleNoCorpseCi:
		ClientUxToggleNoCorpse(item->action == CombatVisualMenuAction::ToggleNoCorpseSi
			? CorpseGroup::Special : CorpseGroup::Common);
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	case CombatVisualMenuAction::ToggleSteady:
		g_sceneView.steady = !g_sceneView.steady;
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	case CombatVisualMenuAction::OpenCampaignOutline:
	case CombatVisualMenuAction::OpenSurvivorGlow:
	case CombatVisualMenuAction::OpenSpotlight:
	case CombatVisualMenuAction::OpenForceCvar:
	case CombatVisualMenuAction::OpenSafeMusic:
	case CombatVisualMenuAction::OpenExplosionFlash:
	case CombatVisualMenuAction::OpenGunFeel:
	case CombatVisualMenuAction::OpenInteractScan:
	case CombatVisualMenuAction::OpenFreeCam:
		MenuNavigate(item->targetPage);
		EngClientCmd("play buttons/button14");
		return true;
	case CombatVisualMenuAction::ToggleFirstPersonTracers:
		g_optClientDisableFirstPersonTracers = !g_optClientDisableFirstPersonTracers;
		ClientUxApplyForceCvars(true);
		SaveSettings();
		Log("menu: client noFirstPersonTracers=%d", g_optClientDisableFirstPersonTracers ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	case CombatVisualMenuAction::ToggleNativeWorldNames:
		g_optNativeWorldNames = !g_optNativeWorldNames;
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	case CombatVisualMenuAction::ToggleLaserOutline:
		g_optLaserSightOutline = !g_optLaserSightOutline;
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return false;
	}
}

bool FreeCamMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageFreeCam) return false;
	g_freeCamSpeed = skeeto_freecam::ClampSpeed(g_freeCamSpeed + direction * 50);
	SaveSettings();
	return true;
}

bool FreeCamMenuKey(int digit) {
	if (g_menuPage != kMenuPageFreeCam) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCombatVisual, 1);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const FreeCamMenuItem* item = FreeCamMenuItemAt(g_menuSub, digit);
	if (!item) return true;
	bool persist = true;  // the speed row and flight itself are not saved settings
	switch (item->action) {
	case FreeCamMenuAction::Toggle:
		g_optFreeCam = !g_optFreeCam;
		if (!g_optFreeCam) FreeCamSetFlying(false);
		break;
	case FreeCamMenuAction::HideVm:
		g_optFreeCamHideVm = !g_optFreeCamHideVm;
		break;
	case FreeCamMenuAction::Speed:
		persist = false;
		break;
	case FreeCamMenuAction::Flip:
		if (!g_optFreeCam) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		FreeCamToggleFlying();
		persist = false;
		break;
	default:
		return true;
	}
	if (persist) SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

void CombatVisualMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageCombatVisual) return;
	wchar_t buf[192]{};
	const int pages = CombatVisualMenuPageCount();
	wchar_t title[160]{};
	swprintf_s(title, UiText(UiId::ClientCombatTitle, L"战斗增强与视听优化  v%s"), SKEETO_VERSION_W);
	if (pages > 1)
		swprintf_s(buf, L"%s (%d/%d)", title, g_menuSub + 1, pages);
	else
		wcscpy_s(buf, title);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, ui.cHint, UiText(UiId::Text_caa31066, L"此页选项在联机服务器内也会生效"));
	int y = 88;
	const int lh = MenuDesignLineH();
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const CombatVisualMenuItem* item = CombatVisualMenuItemAt(g_menuSub, digit);
		if (!item) break;
		wchar_t text[192]{};
		MenuRowStyle color = ui.cText;
		switch (item->action) {
		case CombatVisualMenuAction::ToggleNoCorpseSi:
			swprintf_s(text, _countof(text), UiText(item->labelId, item->labelFallback),
			    MenuOnOff(g_optClientNoCorpseSi));
			color = MenuToggleStyle(g_optClientNoCorpseSi);
			break;
		case CombatVisualMenuAction::ToggleNoCorpseCi:
			swprintf_s(text, _countof(text), UiText(item->labelId, item->labelFallback),
			    MenuOnOff(g_optClientNoCorpseCi));
			color = MenuToggleStyle(g_optClientNoCorpseCi);
			break;
		case CombatVisualMenuAction::OpenSpotlight:
			swprintf_s(text, _countof(text), UiText(item->labelId, item->labelFallback),
			    MenuOnOff(g_optSpotlightVision));
			break;
		case CombatVisualMenuAction::ToggleFirstPersonTracers:
			swprintf_s(text, _countof(text), UiText(item->labelId, item->labelFallback),
			    MenuOnOff(g_optClientDisableFirstPersonTracers));
			color = MenuToggleStyle(g_optClientDisableFirstPersonTracers);
			break;
		case CombatVisualMenuAction::ToggleNativeWorldNames:
			swprintf_s(text, _countof(text), UiText(item->labelId, item->labelFallback),
			    MenuOnOff(g_optNativeWorldNames));
			color = MenuToggleStyle(g_optNativeWorldNames);
			break;
		case CombatVisualMenuAction::ToggleLaserOutline:
			swprintf_s(text, _countof(text), UiText(item->labelId, item->labelFallback),
			    MenuOnOff(g_optLaserSightOutline));
			color = MenuToggleStyle(g_optLaserSightOutline);
			break;
		case CombatVisualMenuAction::ToggleSteady:
			swprintf_s(text, UiText(item->labelId, item->labelFallback),
			    g_sceneView.steady && !SceneShakeAvailable()
			        ? UiText(UiId::SceneSteadyMissing, L"【仅关闭走路起伏】")
			        : MenuOnOff(g_sceneView.steady));
			color = MenuToggleStyle(g_sceneView.steady);
			break;
		case CombatVisualMenuAction::OpenCampaignOutline:
		case CombatVisualMenuAction::OpenSurvivorGlow:
		case CombatVisualMenuAction::OpenForceCvar:
		case CombatVisualMenuAction::OpenSafeMusic:
		case CombatVisualMenuAction::OpenExplosionFlash:
		case CombatVisualMenuAction::OpenGunFeel:
		case CombatVisualMenuAction::OpenInteractScan:
		case CombatVisualMenuAction::OpenFreeCam:
			wcsncpy_s(text, _countof(text), UiText(item->labelId, item->labelFallback), _TRUNCATE);
			break;
		default:
			text[0] = L'\0';
			break;
		}
		MenuRenumberItem(text, _countof(text), digit);
		ui.Line(y, color, text);
		y += lh;
		if (item->hintFallback[0])
			y = SurfWrapDesign(y, ui.cHint, UiText(item->hintId, item->hintFallback), MenuHintGap());
		if (item->warningFallback[0])
			y = SurfWrapDesign(y, RGB(255, 56, 56), UiText(item->warningId, item->warningFallback), MenuHintGap());
		if (item->action == CombatVisualMenuAction::ToggleLaserOutline && g_campaignOutlineRejected)
			y = SurfWrapDesign(y, RGB(255, 56, 56),
			    UiText(UiId::CampaignOutlineUnavailable, L"    当前客户端描边接口核验失败，功能未生效。"),
			    MenuHintGap());
	}
	ui.Footer();
	ui.PageNav(pages);
}

void FreeCamMenuPaint(MenuPagePaint& ui) {
	if (!(g_menuPage == kMenuPageFreeCam)) return;
	wchar_t buf[192]{};

	swprintf_s(buf, 192, UiText(UiId::FreeCamTitle, L"自由镜头  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::FreeCamHint,
	        L"    镜头与身体脱钩：WASD 飞行，Space 上升，Ctrl/Shift 下降，鼠标转向。实验性纯客户端视角，默认关。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::FreeCamBindHint, L"    在「选项 > 键盘/鼠标」的 Skeeto 分区绑定 skeeto_freecam 切换飞行。"),
	    MenuHintGap());
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const FreeCamMenuItem* item = FreeCamMenuItemAt(g_menuSub, digit);
		if (!item) break;
		MenuRowStyle color = ui.cText;
		buf[0] = 0;
		switch (item->action) {
		case FreeCamMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_optFreeCam));
			color = MenuToggleStyle(g_optFreeCam);
			break;
		case FreeCamMenuAction::HideVm:
			swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(g_optFreeCamHideVm));
			color = MenuToggleStyle(g_optFreeCamHideVm);
			break;
		case FreeCamMenuAction::Speed:
			swprintf_s(buf, 192, UiText(item->id, item->text), skeeto_freecam::ClampSpeed(g_freeCamSpeed));
			color = {ui.cAdjust, MenuRowStyle::Shortcut};
			break;
		case FreeCamMenuAction::Flip:
			wcsncpy_s(buf, _countof(buf), UiText(item->id, item->text), _TRUNCATE);
			color = g_optFreeCam ? ui.cText : ui.cMuted;
			break;
		default:
			color = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, color, buf);
		y += lh;
	}
	swprintf_s(buf, 192, UiText(UiId::FreeCamStatus, L"    当前状态：%s"), FreeCamStateText());
	y = SurfWrapDesign(y, ui.cHint, buf, MenuHintGap());
	ui.Footer();
}

void ExplosionFlashPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageExplosionFlash) return;
	ui.Line(10, ui.cTitle, UiText(UiId::ExplosionFlashTitle, L"爆炸闪光强度"));
	ui.Rule();
	int y = 48;
	for (int i = MenuRowBegin(kExplosionFlashMenuItems, g_menuSub);
	    i < MenuRowEnd(kExplosionFlashMenuItems, g_menuSub); ++i) {
		const auto& item = kExplosionFlashMenuItems[i];
		wchar_t buf[128]{};
		swprintf_s(buf, UiText(item.id, item.text), g_sceneView.flash[item.source]);
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust), buf);
		y += MenuDesignLineH();
	}
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::ExplosionFlashRange, L"选中后用 - / + 调节，每次 5%。100% 保留原版，0% 隐藏闪光。"),
	    MenuHintGap());
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::ExplosionFlashShared, L"部分爆炸共用特效。来源不明时保留原版，汽油桶只调节点燃瞬间的光晕。"),
	    MenuHintGap());
	if (ExplosionFlashUnsupported())
		SurfWrapDesign(y, RGB(255, 56, 56),
		    UiText(UiId::ExplosionFlashUnavailable, L"当前客户端粒子渲染接口不可用，设置暂未生效。"),
		    MenuHintGap());
	ui.Footer();
}
