#include "hud/world/skeeto_rescue_notice.h"
#include "menu/pages/skeeto_mate_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"

bool MateAlertHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageMateLast && g_menuPage != kMenuPageMateLow && g_menuPage != kMenuPageMateSave)
		return false;
	const int kind = g_menuPage == kMenuPageMateLast ? 0 : (g_menuPage == kMenuPageMateLow ? 1 : 2);
	bool* opt = kind == 0 ? &g_optMateLastLife : (kind == 1 ? &g_optMateLowHp : &g_optMateSave);
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const MateAlertMenuItem* item = MenuRowAt(kMateAlertMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case MateAlertMenuAction::Toggle:
		*opt = !*opt;
		if (!*opt) MateAlertDropKind(kind);
		if (kind == 2) WorldRescueOptionsChanged();
		break;
	case MateAlertMenuAction::ToggleTexture:
		return MenuSelectChoice(digit);
	case MateAlertMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case MateAlertMenuAction::ResetPosition:
		MateAlertResetKind(kind);
		break;
	default:
		return false;
	}
	ClampMateAlert();
	SaveSettings();
	Log("menu: mate kind=%d on=%d ox=%d oy=%d scale=%d",
		kind, *opt ? 1 : 0, g_matePlace[kind].ox, g_matePlace[kind].oy, g_matePlace[kind].scale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool MateAlertHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageMateLast && g_menuPage != kMenuPageMateLow && g_menuPage != kMenuPageMateSave)
		return false;
	const int kind = g_menuPage == kMenuPageMateLast ? 0 : (g_menuPage == kMenuPageMateLow ? 1 : 2);
	const auto* selected = MenuRowAt(kMateAlertMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == MateAlertMenuAction::ToggleTexture) {
		g_mateAlertTexture[kind] = !g_mateAlertTexture[kind];
		SaveSettings();
		return true;
	}
	g_matePlace[kind].scale = ClampAdd(g_matePlace[kind].scale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
	g_matePlace[kind].scale = HudClampScale(g_matePlace[kind].scale);
	SaveSettings();
	return true;
}