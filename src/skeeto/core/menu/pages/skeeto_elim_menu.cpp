#include "menu/pages/skeeto_elim_menu.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "hud/satellite/skeeto_elim_persist.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "hud/satellite/skeeto_hud.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "hud/satellite/skeeto_elim_hud_externs.h"
#include "shared/skeeto_runtime.h"
#include <cstring>

static void SpeedHudResetPos() {
	g_speedAlign = 5;
	g_speedOffX = 0;
	g_speedOffY = 48;
	g_speedAbs = false;
}

static void RoundTimerHudResetPos() {
	g_timerAlign = 4;
	g_timerOffX = 0;
	g_timerOffY = 10;
	g_timerAbs = false;
}

static void ElimHudMenuCycleMode(int dir) {
	constexpr int modes[] = {0, 2, 1, 3};
	int index = 0;
	while (index < 3 && modes[index] != g_elimMode) ++index;
	const int previous = g_elimMode;
	g_elimMode = modes[MenuCycleWrap(index, 0, 3, dir)];
	if (g_elimMode == 3) {
		g_elimPersistLoaded.store(true, std::memory_order_release);
		const bool active = g_optElim;
		g_elimPersistActive.store(active, std::memory_order_release);
		g_elimPersistDirty.store(active, std::memory_order_release);
	} else if (previous == 3) {
		ElimPersistDeactivate();
	}
}

const wchar_t* ElimHudMenuModeLabel() {
	if (g_elimMode == 3) return UiText(UiId::Text_84853399, L"持久化存储");
	if (g_elimMode == 1) return UiText(UiId::Text_1e490c45, L"章节不重置");
	if (g_elimMode == 2) return UiText(UiId::Text_d9ac0ea8, L"章节重置、团灭清零");
	return UiText(UiId::Text_18dd6f3d, L"章节重置、团灭不清零");
}

bool ElimHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageElimHud) return false;
	if (digit == 0) {
		if (MenuPositionEditing()) {
			MenuSetPositionEditing(false);
			EngClientCmd("play buttons/button11");
			return true;
		}
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	if (MenuPositionEditing()) return true;
	const ElimHudMenuItem* item = MenuRowAt(kElimHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ElimHudMenuAction::Toggle:
		g_optElim = !g_optElim;
		if (g_elimMode == 3) {
			if (g_optElim) {
				g_elimPersistActive.store(true, std::memory_order_release);
				if (!g_elimPersistLoaded.load(std::memory_order_acquire))
					g_elimPersistLoadPending.store(true, std::memory_order_release);
				else
					g_elimPersistDirty.store(true, std::memory_order_release);
			} else {
				ElimPersistDeactivate();
			}
		}
		AttackClearUnusedTrackers();
		break;
	case ElimHudMenuAction::CycleMode:
		return MenuSelectChoice(digit);
	case ElimHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case ElimHudMenuAction::CycleLang:
		return MenuSelectChoice(digit);
	case ElimHudMenuAction::CyclePreset:
		return MenuSelectChoice(digit);
	case ElimHudMenuAction::OpenLineSettings:
		MenuNavigate(kMenuPageElimLines);
		EngClientCmd("play buttons/button14");
		return true;
	case ElimHudMenuAction::ResetCounts:
		ElimResetCounts();
		Log("menu: elim reset");
		EngClientCmd("play buttons/button14");
		return true;
	case ElimHudMenuAction::CycleNumStyle:
		return MenuSelectChoice(digit);
	case ElimHudMenuAction::ToggleTexture:
		return MenuSelectChoice(digit);
	case ElimHudMenuAction::CycleTankMode:
		return MenuSelectChoice(digit);
	case ElimHudMenuAction::TogglePositionEdit:
		MenuSetPositionEditing(true);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return false;
	}
	ClampElimHud();
	SaveSettings();
	Log("menu: elim=%d mode=%d align=%d ox=%d oy=%d font=%d lang=%d show=%d numStyle=%d tankMode=%d",
		g_optElim ? 1 : 0, g_elimMode, g_elimAlign, g_elimOffX, g_elimOffY, g_elimFont,
		g_elimLang, g_elimShow, g_elimNumStyle, g_elimTankMode);
	EngClientCmd("play buttons/button14");
	return true;
}

bool ElimHudLinesMenuKey(int digit) {
	if (g_menuPage != kMenuPageElimLines) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageElimHud);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ElimLinesMenuItem* item = MenuRowAt(kElimLinesMenuItems, g_menuSub, digit);
	if (!item) return false;
	ElimSetLine(item->line, !ElimLineOn(item->line));
	ClampElimHud();
	SaveSettings();
	Log("menu: elimShow=%d", g_elimShow);
	EngClientCmd("play buttons/button14");
	return true;
}

bool SpeedHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageSpeed) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const InstrumentHudMenuItem* item = MenuRowAt(kSpeedMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InstrumentHudMenuAction::Toggle:
		g_optSpeed = !g_optSpeed;
		break;
	case InstrumentHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InstrumentHudMenuAction::ToggleTexture:
		return MenuSelectChoice(digit);
	case InstrumentHudMenuAction::ResetPosition:
		SpeedHudResetPos();
		break;
	default:
		return false;
	}
	ClampSpeedHud();
	SaveSettings();
	Log("menu: speed=%d align=%d ox=%d oy=%d font=%d",
		g_optSpeed ? 1 : 0, g_speedAlign, g_speedOffX, g_speedOffY, g_speedFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool RoundTimerHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageRoundTimer) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const InstrumentHudMenuItem* item = MenuRowAt(kRoundTimerMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InstrumentHudMenuAction::Toggle:
		g_optTimer = !g_optTimer;
		break;
	case InstrumentHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case InstrumentHudMenuAction::ToggleTexture:
		return MenuSelectChoice(digit);
	case InstrumentHudMenuAction::ResetPosition:
		RoundTimerHudResetPos();
		break;
	default:
		return false;
	}
	ClampTimerHud();
	SaveSettings();
	Log("menu: timer=%d align=%d ox=%d oy=%d font=%d",
		g_optTimer ? 1 : 0, g_timerAlign, g_timerOffX, g_timerOffY, g_timerFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool ElimHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageElimHud || MenuPositionEditing()) return false;
	const auto* selected = MenuRowAt(kElimHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action != ElimHudMenuAction::AdjustScale) {
		switch (selected->action) {
		case ElimHudMenuAction::CycleMode: ElimHudMenuCycleMode(dir); break;
		case ElimHudMenuAction::CycleLang:
			g_elimLang = MenuCycleWrap(g_elimLang, 0, 2, dir);
			ElimHudMarkFontDirty();
			break;
		case ElimHudMenuAction::CyclePreset: ElimApplyPreset(g_elimShow == kElimShowAll); break;
		case ElimHudMenuAction::ToggleTexture: g_elimTexture = !g_elimTexture; break;
		case ElimHudMenuAction::CycleTankMode: g_elimTankMode = g_elimTankMode == 0 ? 1 : 0; break;
		case ElimHudMenuAction::CycleNumStyle: g_elimNumStyle = MenuCycleWrap(g_elimNumStyle, 0, 2, dir); break;
		default: return false;
		}
		ClampElimHud();
		SaveSettings();
		return true;
	}
	if (MenuFontAdjustHeld()) {
		g_elimFont = ClampAdd(g_elimFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		ClampElimHud();
		ElimHudMarkFontDirty();
		SaveSettings();
		Log("menu: elimFont=%d", g_elimFont);
		EngClientCmd("play buttons/button14");
	} else {
		g_elimScale = ClampAdd(g_elimScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_elimScale = HudClampScale(g_elimScale);
		SaveSettings();
	}
	return true;
}

bool SpeedHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageSpeed) return false;
	const auto* selected = MenuRowAt(kSpeedMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == InstrumentHudMenuAction::ToggleTexture) {
		g_speedTexture = !g_speedTexture;
		SaveSettings();
		return true;
	}
	if (MenuFontAdjustHeld()) {
		g_speedFont = ClampAdd(g_speedFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		ClampSpeedHud();
		ElimHudInvalidateSpeedTimerFonts();
		SaveSettings();
		Log("menu: speedFont=%d", g_speedFont);
		EngClientCmd("play buttons/button14");
	} else {
		g_speedScale = ClampAdd(g_speedScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_speedScale = HudClampScale(g_speedScale);
		SaveSettings();
	}
	return true;
}

bool RoundTimerHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageRoundTimer) return false;
	const auto* selected = MenuRowAt(kRoundTimerMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == InstrumentHudMenuAction::ToggleTexture) {
		g_timerTexture = !g_timerTexture;
		SaveSettings();
		return true;
	}
	if (MenuFontAdjustHeld()) {
		g_timerFont = ClampAdd(g_timerFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		ClampTimerHud();
		ElimHudInvalidateSpeedTimerFonts();
		SaveSettings();
		Log("menu: timerFont=%d", g_timerFont);
		EngClientCmd("play buttons/button14");
	} else {
		g_timerScale = ClampAdd(g_timerScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_timerScale = HudClampScale(g_timerScale);
		SaveSettings();
	}
	return true;
}
