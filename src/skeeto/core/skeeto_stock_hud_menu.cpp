#include "skeeto_stock_hud_menu.h"
#include "skeeto_proxy_bridge.h"

bool StockHudMenuKey(int digit) {
	if (g_menuPage == kMenuPageHideVanillaHud) {
		if (digit == 0) {
			g_menuPage = 11;
			EngClientCmd("play buttons/button11");
			return true;
		}
		const HideVanillaHudMenuItem* item = SinglePageMenuItemAt(kHideVanillaHudMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case HideVanillaHudMenuAction::ToggleTeam: HudHideToggle(HudHidePart::Team); break;
		case HideVanillaHudMenuAction::ToggleWep: HudHideToggle(HudHidePart::Weapon); break;
		case HideVanillaHudMenuAction::TogglePickup: HudHideToggle(HudHidePart::Pickup); break;
		case HideVanillaHudMenuAction::ToggleProgress: HudHideToggle(HudHidePart::Progress); break;
		case HideVanillaHudMenuAction::ToggleTips: HudHideToggle(HudHidePart::Tips); break;
		case HideVanillaHudMenuAction::ToggleAllCore: HudHideToggle(HudHidePart::Core); break;
		default: return true;
		}
		SaveSettings();
		Log("menu: hudHide team=%d wep=%d pickup=%d progress=%d tips=%d",
			HudHideOptions().team ? 1 : 0, HudHideOptions().weapon ? 1 : 0, HudHideOptions().pickup ? 1 : 0,
			HudHideOptions().progress ? 1 : 0, HudHideOptions().tips ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageEmsHud) {
		if (digit == 0) {
			g_menuPage = 11;
			EngClientCmd("play buttons/button11");
			return true;
		}
		const EmsHudMenuItem* item = SinglePageMenuItemAt(kEmsHudMenuItems, g_menuSub, digit);
		if (!item) return true;
		if (item->action != EmsHudMenuAction::ToggleHideScript) return true;
		HudHideToggleScript();
		SaveSettings();
		Log("menu: hudHideScript=%d", HudHideOptions().script ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}