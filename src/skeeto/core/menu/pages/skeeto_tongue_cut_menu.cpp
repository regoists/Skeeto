#include "menu/pages/skeeto_tongue_cut_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_runtime.h"

static bool TongueCutHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageTongueCutHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageSkeetoScript, 1);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const TongueCutHudMenuItem* item = MenuRowAt(kTongueCutHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case TongueCutHudMenuAction::Toggle:
		g_optClientTongueCutHud = !g_optClientTongueCutHud;
		TongueCutHudClear();
		break;
	case TongueCutHudMenuAction::ToggleReady:
		g_tongueCutReady = !g_tongueCutReady;
		break;
	case TongueCutHudMenuAction::ToggleResult:
		g_tongueCutResult = !g_tongueCutResult;
		if (!g_tongueCutResult) TongueCutHudDropResult();
		break;
	case TongueCutHudMenuAction::ToggleNetComp:
		g_tongueCutNetComp = !g_tongueCutNetComp;
		break;
	case TongueCutHudMenuAction::SelectAdjOffset:
		return MenuSelectChoice(digit);
	case TongueCutHudMenuAction::SelectAdjFlash:
		return MenuSelectChoice(digit);
	case TongueCutHudMenuAction::CycleStyle:
		return MenuSelectChoice(digit);
	case TongueCutHudMenuAction::SelectAdjScale:
		return MenuSelectChoice(digit);
	case TongueCutHudMenuAction::ResetPosition:
		TongueCutHudResetPos();
		break;
	default:
		return false;
	}
	ClampTongueCutHud();
	SaveSettings();
	Log("menu: tongueCut on=%d ready=%d result=%d netComp=%d style=%d",
		g_optClientTongueCutHud ? 1 : 0, g_tongueCutReady ? 1 : 0, g_tongueCutResult ? 1 : 0,
		g_tongueCutNetComp ? 1 : 0, g_tongueCutStyle);
	EngClientCmd("play buttons/button14");
	return true;
}

bool TongueCutHudMenuKey(int digit) {
	return TongueCutHudMenuKeyImpl(digit);
}

bool TongueCutHudMenuAdjust(int dir) {
	if (!g_menuVisible || g_menuPage != kMenuPageTongueCutHud) return false;
	const auto* item = MenuRowAt(kTongueCutHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item) return true;
	if (item->action == TongueCutHudMenuAction::CycleStyle)
		g_tongueCutStyle = !g_tongueCutStyle;
	else if (item->action == TongueCutHudMenuAction::SelectAdjOffset)
		g_tongueCutOffsetMs = ClampAdd(g_tongueCutOffsetMs, dir * 10, -300, 300);
	else if (item->action == TongueCutHudMenuAction::SelectAdjFlash)
		g_tongueCutFlashMs = ClampAdd(g_tongueCutFlashMs, dir * 10, 100, 600);
	else
		g_tongueCutScale = ClampAdd(g_tongueCutScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
	ClampTongueCutHud();
	SaveSettings();
	Log("menu: tongueCut offset=%d flash=%d scale=%d",
		g_tongueCutOffsetMs, g_tongueCutFlashMs, g_tongueCutScale);
	EngClientCmd("play buttons/button14");
	return true;
}