#include "menu/pages/skeeto_interact_scan_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "clientux/scan/skeeto_clientux_scan.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "settings/skeeto_listen_local_settings.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "settings/skeeto_scan_outline_settings.h"
#include "clientux/system/skeeto_no_corpse_externs.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "clientux/system/skeeto_corpse_dissolve.h"
#include "shared/skeeto_render_effects.h"
#include "shared/skeeto_acid_externs.h"
#include "clientux/scan/skeeto_acid_outline.h"
#include "clientux/system/skeeto_hold_to_fire_externs.h"

bool InteractScanMenuAdjust(int direction) {
	if (g_menuPage != kMenuPageInteractScan) return false;
	const InteractScanMenuItem* item = InteractScanMenuItemAt(g_interactScanSel / kMenuItemsPerPage, g_interactScanSel % kMenuItemsPerPage + 1);
	if (!item || !InteractScanAdjustable(item->action)) return true;
	if (item->action == InteractScanMenuAction::AdjustRadius) {
		const int next = ClampAdd(g_interactScanRadius, direction * 200, 400, 3200);
		if (next == g_interactScanRadius) return true;
		g_interactScanRadius = next;
	} else {
		const int next = ClampAdd(g_interactScanHoldSec, direction, 1, 15);
		if (next == g_interactScanHoldSec) return true;
		g_interactScanHoldSec = next;
	}
	SaveSettings();
	return true;
}

bool InteractScanMenuKey(int digit) {
	if (g_menuPage == kMenuPageInteractScanFilter) {
		if (digit == 0) {
			MenuNavigate(kMenuPageInteractScan);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const InteractScanFilterMenuItem* item = InteractScanFilterMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		g_interactScanCat ^= item->bit;
		g_interactScanCat &= kInteractScanCatAll;
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage != kMenuPageInteractScan) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageCombatVisual);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const InteractScanMenuItem* item = InteractScanMenuItemAt(g_menuSub, digit);
	if (!item) return true;
	if (InteractScanAdjustable(item->action)) {
		g_interactScanSel = g_menuSub * kMenuItemsPerPage + digit - 1;
		EngClientCmd("play buttons/button14");
		return true;
	}
	switch (item->action) {
	case InteractScanMenuAction::Toggle:
		g_optInteractScan = !g_optInteractScan;
		if (!g_optInteractScan) g_interactScanRelease = true;
		break;
	case InteractScanMenuAction::CycleColor:
		g_interactScanColor = (AcidOutlineNormColor(g_interactScanColor) + 1) % kAcidOutlineColorCount;
		break;
	case InteractScanMenuAction::OpenFilter:
		MenuNavigate(kMenuPageInteractScanFilter);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return true;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

static void MenuAdjustViewRoll(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageViewRollSetup) return;
	if (g_viewRollAdjSel == 1) {
		g_optLocalViewRollSpeed += delta * 10;
		ClampLocalViewRollSpeed();
		Log("menu: localViewRollSpeed=%d on=%d", g_optLocalViewRollSpeed, g_optLocalViewRoll ? 1 : 0);
	} else {
		g_optLocalViewRollAngle += delta;
		ClampLocalViewRollAngle();
		Log("menu: localViewRollAngle=%d on=%d", g_optLocalViewRollAngle, g_optLocalViewRoll ? 1 : 0);
	}
	ClientUxApplyViewRoll(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustDissolveMs(int delta) {
	if (!g_menuVisible || g_menuPage != kMenuPageDissolveSetup) return;
	int v = g_optClientDissolveMs + delta;
	if (v < kDissMsMin) v = kDissMsMin;
	if (v > kDissMsMax) v = kDissMsMax;
	if (v == g_optClientDissolveMs) return;
	g_optClientDissolveMs = v;
	SaveSettings();
	Log("menu: clientDissolveMs=%d", g_optClientDissolveMs);
	EngClientCmd("play buttons/button14");
}

bool ClientUxScanMenuAdjust(int direction) {
	if (g_menuPage == kMenuPageViewRollSetup) {
		MenuAdjustViewRoll(direction);
		return true;
	}
	if (g_menuPage == kMenuPageAcidOutlineSetup) {
		MenuCycleAcidOutlineRadius(direction);
		return true;
	}
	if (g_menuPage == kMenuPageAlarmCarGlow) {
		MenuCycleAlarmCarGlowRange(direction);
		SaveSettings();
		return true;
	}
	if (g_menuPage == kMenuPageDissolveSetup) {
		MenuAdjustDissolveMs(direction * kDissMsStep);
		return true;
	}
	return false;
}

bool ClientUxScanMenuKey(int digit) {
	if (g_menuPage == kMenuPageAlarmCarGlow) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript, 2);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const AlarmCarGlowMenuItem* item = AlarmCarGlowMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case AlarmCarGlowMenuAction::Toggle:
			g_optAlarmCarGlow = !g_optAlarmCarGlow;
			if (!g_optAlarmCarGlow) AlarmCarGlowClear(true);
			break;
		case AlarmCarGlowMenuAction::CycleRange:
			MenuCycleAlarmCarGlowRange(+1);
			break;
		case AlarmCarGlowMenuAction::CycleColor:
			MenuCycleAlarmCarGlowColor();
			break;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageViewRollSetup) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ViewRollMenuItem* item = ViewRollMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ViewRollMenuAction::Toggle:
			g_optLocalViewRoll = !g_optLocalViewRoll;
			ClientUxApplyViewRoll(true);
			SaveSettings();
			Log("menu: clientViewRoll=%d angle=%d speed=%d",
				g_optLocalViewRoll ? 1 : 0, g_optLocalViewRollAngle, g_optLocalViewRollSpeed);
			break;
		case ViewRollMenuAction::SelectAngle:
			g_viewRollAdjSel = 0;
			break;
		case ViewRollMenuAction::SelectSpeed:
			g_viewRollAdjSel = 1;
			break;
		}
		MenuMarkDirty();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageCampaignOutline) {
		if (digit == 0) {
			MenuNavigate(kMenuPageCombatVisual);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const auto* item = MenuRowAt(kCampaignOutlineMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case CampaignOutlineMenuAction::Car: g_optCampaignTankPropOutline = !g_optCampaignTankPropOutline; break;
		case CampaignOutlineMenuAction::Witch: g_optCampaignWitchOutline = !g_optCampaignWitchOutline; break;
		case CampaignOutlineMenuAction::TankBody: g_optCampaignTankBodyOutline = !g_optCampaignTankBodyOutline; break;
		case CampaignOutlineMenuAction::TankBodyColor: g_campaignTankBodyColor = (g_campaignTankBodyColor + 1) % kAcidOutlineColorCount; break;
		case CampaignOutlineMenuAction::CarColor: g_campaignTankPropColor = (g_campaignTankPropColor + 1) % kAcidOutlineColorCount; break;
		case CampaignOutlineMenuAction::WitchColor: g_campaignWitchColor = (g_campaignWitchColor + 1) % kAcidOutlineColorCount; break;
		case CampaignOutlineMenuAction::Range:
			g_campaignOutlineRange = g_campaignOutlineRange == 600 ? 1000 : g_campaignOutlineRange == 1000 ? 1500 : g_campaignOutlineRange == 1500 ? 2000 : 600;
			break;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageAcidOutlineSetup) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript, 1);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const AcidOutlineMenuItem* item = AcidOutlineMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case AcidOutlineMenuAction::Toggle:
			AcidOutlineSetEnabled(!g_optClientAcidOutline);
			Log("menu: clientAcidOutline=%d", g_optClientAcidOutline ? 1 : 0);
			SaveSettings();
			EngClientCmd("play buttons/button14");
			return true;
		case AcidOutlineMenuAction::CycleRadius:
			MenuCycleAcidOutlineRadius(+1);
			return true;
		case AcidOutlineMenuAction::CycleWidth:
			MenuCycleAcidOutlineWidth();
			return true;
		case AcidOutlineMenuAction::CycleColor:
			MenuCycleAcidOutlineColor();
			return true;
		}
		return true;
	}
	if (g_menuPage == kMenuPageDissolveSetup) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript, 1);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const DissolveMenuItem* item = DissolveMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case DissolveMenuAction::ToggleSi:
			g_optClientCorpseDissolve = !g_optClientCorpseDissolve;
			if (g_optClientCorpseDissolve && g_optClientNoCorpseSi) {
				g_optClientNoCorpseSi = false;
				ClientUxApplyNoCorpseCvars(true);
				ClientUxDropNoCorpseKind(true);
				if (!g_optClientNoCorpseCi) ClientUxReleaseNoCorpseTracks();
			}
			Log("menu: clientCorpseDissolveSi=%d", g_optClientCorpseDissolve ? 1 : 0);
			break;
		case DissolveMenuAction::ToggleCi:
			g_optClientCorpseDissolveCi = !g_optClientCorpseDissolveCi;
			if (g_optClientCorpseDissolveCi && g_optClientNoCorpseCi) {
				g_optClientNoCorpseCi = false;
				ClientUxApplyNoCorpseCvars(true);
				ClientUxDropNoCorpseKind(false);
				if (!g_optClientNoCorpseSi) ClientUxReleaseNoCorpseTracks();
			}
			Log("menu: clientCorpseDissolveCi=%d", g_optClientCorpseDissolveCi ? 1 : 0);
			break;
		case DissolveMenuAction::CycleType:
			g_optClientDissolveType = (g_optClientDissolveType + 1) % 4;
			Log("menu: clientDissolveType=%d", g_optClientDissolveType);
			break;
		case DissolveMenuAction::AdjustMs:
			return true;
		case DissolveMenuAction::ToggleRagClean:
			g_optClientDissolveRagClean = !g_optClientDissolveRagClean;
			if (!g_optClientDissolveRagClean) g_dissRagCleanNextAt = 0;
			Log("menu: clientDissolveRagClean=%d", g_optClientDissolveRagClean ? 1 : 0);
			break;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageShotgunReload) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ShotgunReloadMenuItem* item = ShotgunReloadMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ShotgunReloadMenuAction::TogglePump: g_optShotgunReloadPump = !g_optShotgunReloadPump; break;
		case ShotgunReloadMenuAction::ToggleAuto: g_optShotgunReloadAuto = !g_optShotgunReloadAuto; break;
		}
		SaveSettings();
		Log("menu: shotgunReload pump=%d auto=%d", g_optShotgunReloadPump ? 1 : 0, g_optShotgunReloadAuto ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}

