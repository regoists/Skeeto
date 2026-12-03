#include "skeeto_client_feature_menu.h"
#include "skeeto_client_visual_settings.h"
#include "skeeto_clientux_settings.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_hub_menu_externs.h"
#include "skeeto_script_extras.h"
#include "skeeto_screenfade.h"
#include "skeeto_throw_land.h"
#include "skeeto_client_feature_menu_externs.h"

bool ClientFeatureHubMenuKey(int digit) {
	if (g_menuPage != kMenuPageSilentSi && g_menuPage != kMenuPageBotNames && g_menuPage != kMenuPageBotNameEdit
		&& g_menuPage != kMenuPageParryFlash && g_menuPage != kMenuPageThrowLand)
		return false;

	if (g_menuPage == kMenuPageSilentSi) {
		if (digit == 0) {
			g_menuPage = kMenuPageClientConvenience;
			g_menuSub = 0;
			EngClientCmd("play buttons/button11");
			return true;
		}
		const SilentSiMenuItem* item = SinglePageMenuItemAt(kSilentSiMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case SilentSiMenuAction::Toggle:
			g_optClientSilentSi = !g_optClientSilentSi;
			SilentSiClear(g_optClientSilentSi && EngInGame());
			SilentSiMenuInvalidatePrepared();
			if (g_optClientSilentSi && SilentSiPrepareSounds() && EngInGame())
				SilentSiMenuScheduleTestIfInGame();
			Log("menu: clientSilentSi=%d", g_optClientSilentSi ? 1 : 0);
			break;
		case SilentSiMenuAction::ToggleProximity:
			g_optClientSilentSiProximity = !g_optClientSilentSiProximity;
			SilentSiMenuArmProximitySlots();
			Log("menu: clientSilentSiProximity=%d", g_optClientSilentSiProximity ? 1 : 0);
			break;
		case SilentSiMenuAction::CycleSource:
			g_optClientSilentSiSource = (g_optClientSilentSiSource + 1) % 2;
			SilentSiMenuInvalidatePrepared();
			SilentSiPrepareSounds();
			if (g_optClientSilentSi && EngInGame())
				SilentSiMenuScheduleTestIfInGame();
			Log("menu: clientSilentSiSource=%d", g_optClientSilentSiSource);
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageBotNames) {
		if (digit == 0) {
			g_menuPage = kMenuPageClientConvenience;
			g_menuSub = 0;
			g_menuPagePrev = kMenuPageClientConvenience;
			g_botNameMenuStatus[0] = 0;
			EngClientCmd("play buttons/button11");
			return true;
		}
		const BotNamesMenuItem* item = SinglePageMenuItemAt(kBotNamesMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case BotNamesMenuAction::Toggle:
			g_optClientBotNames = !g_optClientBotNames;
			SaveSettings();
			Log("menu: clientBotNames=%d", g_optClientBotNames ? 1 : 0);
			EngClientCmd("play buttons/button14");
			return true;
		case BotNamesMenuAction::OpenEditRole0:
		case BotNamesMenuAction::OpenEditRole1:
		case BotNamesMenuAction::OpenEditRole2:
		case BotNamesMenuAction::OpenEditRole3:
		case BotNamesMenuAction::OpenEditRole4:
		case BotNamesMenuAction::OpenEditRole5:
		case BotNamesMenuAction::OpenEditRole6:
		case BotNamesMenuAction::OpenEditRole7:
			g_botNameMenuRole = (int)item->action - (int)BotNamesMenuAction::OpenEditRole0;
			g_botNameMenuStatus[0] = 0;
			g_menuPage = kMenuPageBotNameEdit;
			EngClientCmd("play buttons/button14");
			return true;
		default:
			return true;
		}
	}

	if (g_menuPage == kMenuPageBotNameEdit) {
		if (digit == 0) {
			g_menuPage = kMenuPageBotNames;
			g_botNameMenuStatus[0] = 0;
			EngClientCmd("play buttons/button11");
			return true;
		}
		if (digit == 1) {
			EngClientCmd(BotNameApplyClipboard(g_botNameMenuRole)
				? "play buttons/button14" : "play buttons/button10");
			return true;
		}
		if (digit == 2) {
			if (g_botNameMenuRole < 0 || g_botNameMenuRole >= kBotNameCount) return true;
			BotNameResetValue(g_botNameMenuRole);
			SaveSettings();
			wcscpy_s(g_botNameMenuStatus, 128, UiText(UiId::Text_8b985de7, L"已恢复：该角色现在跟随原版或其它 Mod 的名字。"));
			Log("bot names: reset role=%s", kBotNameDefs[g_botNameMenuRole].setting);
			EngClientCmd("play buttons/button14");
			return true;
		}
		return true;
	}

	if (g_menuPage == kMenuPageParryFlash) {
		if (digit == 0) {
			g_menuPage = kMenuPageSkeetoScript;
			g_menuSub = 2;
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ParryFlashMenuItem* item = ParryFlashMenuItemAt(g_menuSub, digit);
		if (!item) return true;
		if (item->action == ParryFlashMenuAction::CycleSound) {
			ParrySoundCycle();
			SaveSettings();
			EngClientCmd("play buttons/button14");
			return true;
		}
		if (item->action == ParryFlashMenuAction::CycleFlashDuration) {
			g_parryFlashDurationTenths = g_parryFlashDurationTenths == 6 ? 1 : g_parryFlashDurationTenths + 1;
			SaveSettings();
			EngClientCmd("play buttons/button14");
			return true;
		}
		bool* value = ParryFlashMenuValue(item->action);
		if (!value) return true;
		*value = !*value;
		if (item->action == ParryFlashMenuAction::ToggleMaster && !g_optParry) {
			ScriptExtrasClearParry();
			ClientUxClearScreenFadeKind(3);
		}
		if (item->action == ParryFlashMenuAction::ToggleWhiteFlash && !g_optParryWhiteFlash)
			ClientUxClearScreenFadeKind(3);
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}

	if (g_menuPage == kMenuPageThrowLand) {
		if (digit == 0) {
			g_menuPage = kMenuPageWorldHud;
			MenuSubSync();
			g_menuSub = ThrowLandParentSubpageForMenu();
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ThrowLandMenuItem* item = SinglePageMenuItemAt(kThrowLandMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case ThrowLandMenuAction::ToggleEnabled:
			g_optClientThrowLand = !g_optClientThrowLand;
			if (!g_optClientThrowLand) g_throwLandReset.store(true, std::memory_order_relaxed);
			break;
		case ThrowLandMenuAction::CycleStyle:
			g_throwLandStyle = (g_throwLandStyle + 1) % kThrowStyleCount;
			break;
		case ThrowLandMenuAction::CycleRefreshRate:
			g_throwLandHz = ThrowLandCycleRefreshHz(g_throwLandHz);
			break;
		case ThrowLandMenuAction::CycleShowMode:
			g_throwLandOnAttack = !g_throwLandOnAttack;
			g_throwLandReset.store(true, std::memory_order_relaxed);
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}

	return false;
}