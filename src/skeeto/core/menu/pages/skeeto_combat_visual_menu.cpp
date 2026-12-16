#include "menu/pages/skeeto_combat_visual_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "view/skeeto_freecam.h"
#include "view/skeeto_freecam_fpb.h"
#include "menu/pages/skeeto_interact_scan_menu.h"

bool CombatVisualMenuKey(int digit) {
	if (g_menuPage != kMenuPageCombatVisual) return false;
	if (digit == 0) {
		g_menuPage = 0;
		g_menuSub = 1;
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
	case CombatVisualMenuAction::OpenGunFeel:
	case CombatVisualMenuAction::OpenInteractScan:
	case CombatVisualMenuAction::OpenLighting:
	case CombatVisualMenuAction::OpenFreeCam:
		g_menuPage = item->targetPage;
		if (item->action != CombatVisualMenuAction::OpenSpotlight) g_menuSub = 0;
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
		g_menuPage = kMenuPageCombatVisual;
		g_menuSub = 1;
		g_menuPagePrev = kMenuPageCombatVisual;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const FreeCamMenuItem* item = FreeCamMenuItemAt(digit);
	if (!item) return true;
	switch (item->action) {
	case FreeCamMenuAction::Toggle:
		g_optFreeCam = !g_optFreeCam;
		if (!g_optFreeCam) FreeCamSetFlying(false);
		break;
	case FreeCamMenuAction::HideVm:
		g_optFreeCamHideVm = !g_optFreeCamHideVm;
		break;
	case FreeCamMenuAction::Speed:
		break;
	case FreeCamMenuAction::Flip:
		if (!g_optFreeCam) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		FreeCamToggleFlying();
		break;
	default:
		return true;
	}
	SaveSettings();
	MenuMarkDirty();
	EngClientCmd("play buttons/button14");
	return true;
}

bool SceneLightKey(int digit, int dir) {
	if (g_menuPage != kMenuPageSceneLighting) return false;
	if (digit == 0) {
		if (dir) return true;
		g_menuPage = kMenuPageCombatVisual;
		g_menuSub = 1;
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (digit < 1 || digit > (int)_countof(kSceneLightItems)) return true;
	auto& s = g_sceneView;
	auto tune = [&](int& v, int step, int lo, int hi) {
		if (!dir) { MenuSelectChoice(digit); return; }
		v = ClampAdd(v,dir*step,lo,hi);
		SaveSettings();
		EngClientCmd("play buttons/button14");
	};
	switch (kSceneLightItems[digit-1].action) {
	case SceneLightAction::Enable:
		s.enabled = !s.enabled;
		if (s.enabled && g_optClientFullbright) {
			g_optClientFullbright = false;
			ClientUxApplyForceCvars(true);
		}
		break;
	case SceneLightAction::Auto: s.automatic = !s.automatic; break;
	case SceneLightAction::Low: s.low = !s.low; break;
	case SceneLightAction::Floor: tune(s.floor,1,0,64); return true;
	case SceneLightAction::Target: if (s.automatic) tune(s.target,5,15,90); return true;
	case SceneLightAction::Rate: if (s.automatic) tune(s.rate,10,10,400); return true;
	case SceneLightAction::Exposure: if (!s.automatic) tune(s.exposure,5,25,400); return true;
	case SceneLightAction::Bloom: if (!s.low) tune(s.bloom,5,0,200); return true;
	case SceneLightAction::Reset: {
		const bool enabled = s.enabled, steady = s.steady;
		s = {}; s.enabled = enabled; s.steady = steady;
		break;
	}
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
