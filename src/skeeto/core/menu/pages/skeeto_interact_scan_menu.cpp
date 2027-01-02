#include "menu/pages/skeeto_interact_scan_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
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
	const InteractScanMenuItem* item = InteractScanMenuItemAt(g_menuSub, MenuChoiceDigit());
	if (!item) return true;
	if (item->action == InteractScanMenuAction::CycleColor) {
		g_interactScanColor = MenuCycleWrap(g_interactScanColor, 0, kAcidOutlineColorCount - 1, direction);
		SaveSettings();
		return true;
	}
	if (!InteractScanAdjustable(item->action)) return true;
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
	if (InteractScanAdjustable(item->action)) return MenuSelectChoice(digit);
	switch (item->action) {
	case InteractScanMenuAction::Toggle:
		g_optInteractScan = !g_optInteractScan;
		if (!g_optInteractScan) g_interactScanRelease = true;
		break;
	case InteractScanMenuAction::CycleColor:
		return MenuSelectChoice(digit);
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
	const auto* selected = ViewRollMenuItemAt(g_menuSub, MenuChoiceDigit());
	if (!selected) return;
	if (selected->action == ViewRollMenuAction::SelectSpeed) {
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
	const int digit = MenuChoiceDigit();
	if (!digit) return false;
	if (g_menuPage == kMenuPageViewRollSetup) {
		MenuAdjustViewRoll(direction);
		return true;
	}
	if (g_menuPage == kMenuPageAcidOutlineSetup) {
		const auto* item = AcidOutlineMenuItemAt(g_menuSub, digit);
		if (!item) return false;
		switch (item->action) {
		case AcidOutlineMenuAction::CycleRadius: MenuCycleAcidOutlineRadius(direction); break;
		case AcidOutlineMenuAction::CycleWidth: MenuCycleAcidOutlineWidth(direction); break;
		case AcidOutlineMenuAction::CycleColor: MenuCycleAcidOutlineColor(direction); break;
		default: return false;
		}
		return true;
	}
	if (g_menuPage == kMenuPageAlarmCarGlow) {
		const auto* item = AlarmCarGlowMenuItemAt(g_menuSub, digit);
		if (!item) return false;
		if (item->action == AlarmCarGlowMenuAction::CycleColor) MenuCycleAlarmCarGlowColor(direction);
		else if (item->action == AlarmCarGlowMenuAction::CycleRange) MenuCycleAlarmCarGlowRange(direction);
		else return false;
	} else if (g_menuPage == kMenuPageCampaignOutline) {
		const auto* item = MenuRowAt(kCampaignOutlineMenuItems, g_menuSub, digit);
		if (!item) return false;
		static constexpr int ranges[] = {600, 1000, 1500, 2000};
		switch (item->action) {
		case CampaignOutlineMenuAction::TankBodyColor:
			g_campaignTankBodyColor = MenuCycleWrap(g_campaignTankBodyColor, 0, kAcidOutlineColorCount - 1, direction);
			break;
		case CampaignOutlineMenuAction::CarColor:
			g_campaignTankPropColor = MenuCycleWrap(g_campaignTankPropColor, 0, kAcidOutlineColorCount - 1, direction);
			break;
		case CampaignOutlineMenuAction::WitchColor:
			g_campaignWitchColor = MenuCycleWrap(g_campaignWitchColor, 0, kAcidOutlineColorCount - 1, direction);
			break;
		case CampaignOutlineMenuAction::Range:
			g_campaignOutlineRange = MenuCycleValue(ranges, g_campaignOutlineRange, direction);
			break;
		default: return false;
		}
	} else if (g_menuPage == kMenuPageDissolveSetup) {
		const auto* item = DissolveMenuItemAt(g_menuSub, digit);
		if (!item) return false;
		if (item->action == DissolveMenuAction::AdjustMs) {
			MenuAdjustDissolveMs(direction * kDissMsStep);
			return true;
		}
		if (item->action != DissolveMenuAction::CycleType) return false;
		g_optClientDissolveType = MenuCycleWrap(g_optClientDissolveType, 0, 3, direction);
	} else return false;
	SaveSettings();
	return true;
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
		case AlarmCarGlowMenuAction::CycleColor:
			return MenuSelectChoice(digit);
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
		case ViewRollMenuAction::SelectSpeed:
			return MenuSelectChoice(digit);
		}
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
		case CampaignOutlineMenuAction::TankBodyColor:
		case CampaignOutlineMenuAction::CarColor:
		case CampaignOutlineMenuAction::WitchColor:
		case CampaignOutlineMenuAction::Range:
			return MenuSelectChoice(digit);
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
		case AcidOutlineMenuAction::CycleWidth:
		case AcidOutlineMenuAction::CycleColor:
			return MenuSelectChoice(digit);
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
				ClientUxDropNoCorpseKind(true);
				if (!g_optClientNoCorpseCi) ClientUxReleaseNoCorpseTracks();
			}
			if (g_optClientNoCorpseCi || ClientUxCorpseLimitOwned()) ClientUxApplyNoCorpseCvars(true);
			Log("menu: clientCorpseDissolveSi=%d", g_optClientCorpseDissolve ? 1 : 0);
			break;
		case DissolveMenuAction::ToggleCi:
			g_optClientCorpseDissolveCi = !g_optClientCorpseDissolveCi;
			if (g_optClientCorpseDissolveCi && g_optClientNoCorpseCi) {
				g_optClientNoCorpseCi = false;
				ClientUxDropNoCorpseKind(false);
				if (!g_optClientNoCorpseSi) ClientUxReleaseNoCorpseTracks();
			}
			if (g_optClientNoCorpseSi || ClientUxCorpseLimitOwned()) ClientUxApplyNoCorpseCvars(true);
			Log("menu: clientCorpseDissolveCi=%d", g_optClientCorpseDissolveCi ? 1 : 0);
			break;
		case DissolveMenuAction::CycleType:
		case DissolveMenuAction::AdjustMs:
			return MenuSelectChoice(digit);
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
