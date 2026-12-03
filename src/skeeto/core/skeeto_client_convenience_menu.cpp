#include "skeeto_client_convenience_menu.h"
#include "skeeto_cfg_override_externs.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_hub_menu_externs.h"

bool ClientConvenienceMenuKey(int digit) {
	if (g_menuPage != kMenuPageClientConvenience) return false;

	if (digit == 0) {
		g_menuPage = 0;
		g_menuSub = 1;
		g_menuPagePrev = 0;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ClientConvenienceMenuItem* item = ClientConvenienceMenuItemAt(g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ClientConvenienceMenuAction::OpenBotNames:
		g_menuPage = kMenuPageBotNames;
		g_botNameMenuStatus[0] = 0;
		EngClientCmd("play buttons/button14");
		return true;
	case ClientConvenienceMenuAction::ToggleIdleFlashlight:
		g_optClientIdleFlashlight = !g_optClientIdleFlashlight;
		IdleFlashlightResetState("menu");
		Log("menu: clientIdleFlashlight=%d", g_optClientIdleFlashlight ? 1 : 0);
		break;
	case ClientConvenienceMenuAction::ToggleIdleViewRestore:
		g_optClientIdleViewRestore = !g_optClientIdleViewRestore;
		if (!g_optClientIdleViewRestore)
			IdleViewRestoreReset("menu");
		Log("menu: clientIdleViewRestore=%d", g_optClientIdleViewRestore ? 1 : 0);
		break;
	case ClientConvenienceMenuAction::ToggleIdlePersonRestore:
		g_optClientIdlePersonRestore = !g_optClientIdlePersonRestore;
		IdlePersonRestoreReset();
		break;
	case ClientConvenienceMenuAction::ToggleIdleWeaponRestore:
		g_optClientIdleWepRestore = !g_optClientIdleWepRestore;
		if (!g_optClientIdleWepRestore) IdleWepRestoreReset("menu");
		Log("menu: clientIdleWepRestore=%d", g_optClientIdleWepRestore ? 1 : 0);
		break;
	case ClientConvenienceMenuAction::ToggleAutoClearDatacache:
		g_optClientAutoClearDatacache = !g_optClientAutoClearDatacache;
		if (!g_optClientAutoClearDatacache)
			MemoryHudCancelAutoClearPending();
		Log("menu: clientAutoClearDatacache=%d", g_optClientAutoClearDatacache ? 1 : 0);
		break;
	case ClientConvenienceMenuAction::ClearDatacacheNow:
		MemoryHudRequestManualClear();
		EngClientCmd("play buttons/button14");
		return true;
	case ClientConvenienceMenuAction::OpenCfgOverride:
		g_menuPage = kMenuPageCfgOverride;
		g_menuSub = 0;
		if (g_cfgOvNeedScan) CfgOvMenuScanPresets();
		if (g_cfgOverridePreset[0] && !g_cfgOvLoaded)
			CfgOvMenuLoadCurrent();
		EngClientCmd("play buttons/button14");
		return true;
	case ClientConvenienceMenuAction::OpenSilentSi:
		g_menuPage = kMenuPageSilentSi;
		EngClientCmd("play buttons/button14");
		return true;
	case ClientConvenienceMenuAction::OpenWModelScale:
		g_menuPage = kMenuPageWModelScale;
		g_menuSub = 0;
		EngClientCmd("play buttons/button14");
		return true;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}
