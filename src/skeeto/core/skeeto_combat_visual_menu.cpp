#include "skeeto_combat_visual_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_no_corpse.h"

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
	case CombatVisualMenuAction::OpenCampaignOutline:
	case CombatVisualMenuAction::OpenSurvivorGlow:
	case CombatVisualMenuAction::OpenSpotlight:
	case CombatVisualMenuAction::OpenForceCvar:
	case CombatVisualMenuAction::OpenSafeMusic:
	case CombatVisualMenuAction::OpenGunFeel:
	case CombatVisualMenuAction::OpenInteractScan:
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