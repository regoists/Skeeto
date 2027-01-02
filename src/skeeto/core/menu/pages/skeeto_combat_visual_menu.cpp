#include "menu/pages/skeeto_combat_visual_menu.h"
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
		g_optClientNoCorpseSi = !g_optClientNoCorpseSi;
		if (g_optClientNoCorpseSi) g_optClientCorpseDissolve = false;
		Log("menu: clientNoCorpseSi=%d", g_optClientNoCorpseSi ? 1 : 0);
		ClientUxApplyNoCorpseCvars(true);
		if (!g_optClientNoCorpseSi) ClientUxDropNoCorpseKind(true);
		if (!g_optClientNoCorpseSi && !g_optClientNoCorpseCi) ClientUxReleaseNoCorpseTracks();
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	case CombatVisualMenuAction::ToggleNoCorpseCi:
		g_optClientNoCorpseCi = !g_optClientNoCorpseCi;
		if (g_optClientNoCorpseCi) g_optClientCorpseDissolveCi = false;
		Log("menu: clientNoCorpseCi=%d", g_optClientNoCorpseCi ? 1 : 0);
		ClientUxApplyNoCorpseCvars(true);
		if (!g_optClientNoCorpseCi) ClientUxDropNoCorpseKind(false);
		if (!g_optClientNoCorpseSi && !g_optClientNoCorpseCi) ClientUxReleaseNoCorpseTracks();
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
