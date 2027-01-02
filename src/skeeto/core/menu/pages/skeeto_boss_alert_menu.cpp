#include "menu/pages/skeeto_boss_alert_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/satellite/skeeto_notice_hud_externs.h"
#include "hud/world/skeeto_tank_notice_hud.h"
#include "hud/world/skeeto_tank_rock_notice.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_bounded_step.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/world.generated.h"
#include "skeeto_version.generated.h"

bool WitchStartleHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageWitchStartleHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kWitchStartleHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case WitchStartleHudMenuAction::Toggle:
		g_optWitchStartleHud = !g_optWitchStartleHud;
		if (!g_optWitchStartleHud) WitchStartleHudClear();
		break;
	case WitchStartleHudMenuAction::AdjustScale:
	case WitchStartleHudMenuAction::CycleFont:
		return MenuSelectChoice(digit);
	case WitchStartleHudMenuAction::ResetPosition:
		WitchStartleHudResetPos();
		Log("menu: witch startle pos reset");
		break;
	default:
		return true;
	}
	ClampWitchStartleHud();
	SaveSettings();
	Log("menu: witchStartleHud=%d ox=%d oy=%d font=%d",
		g_optWitchStartleHud ? 1 : 0, g_witchStartleHudOffX, g_witchStartleHudOffY,
		g_witchStartleHudFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool WitchStartleHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageWitchStartleHud) return false;
	const auto* selected = MenuRowAt(kWitchStartleHudMenuItems, g_menuSub, MenuChoiceDigit());
	if ((selected && selected->action == WitchStartleHudMenuAction::CycleFont) || MenuFontAdjustHeld()) {
		g_witchStartleHudFont = ClampAdd(g_witchStartleHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		WitchStartleHudInvalidateFont();
		ClampWitchStartleHud();
		SaveSettings();
	} else MenuBumpHudScale(g_witchStartleHudScale, dir * kHudScaleStep);
	return true;
}

void WitchStartleHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageWitchStartleHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_1f21b694, L"惊扰女巫提示 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
		UiText(UiId::Text_8ec7c228, L"直接监听 witch_harasser_set，只提示首次惊扰。显示玩家名或人机角色名，不用 userid。"), MenuHintGap());
	for (int i = MenuRowBegin(kWitchStartleHudMenuItems, g_menuSub); i < MenuRowEnd(kWitchStartleHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kWitchStartleHudMenuItems[i].action) {
		case WitchStartleHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_30d643ce, L"[1] 显示惊扰女巫提示 HUD %s"), MenuOnOff(g_optWitchStartleHud));
			rowColor = MenuToggleStyle(g_optWitchStartleHud);
			break;
		case WitchStartleHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
				g_witchStartleHudScale, g_witchStartleHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case WitchStartleHudMenuAction::CycleFont:
			swprintf_s(buf, _countof(buf), UiText(UiId::Text_de91b2a4, L"[3] 字号 【%d】"), g_witchStartleHudFont);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case WitchStartleHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_96a4811a, L"[4] 复位位置（上中）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kWitchStartleHudMenuItems[i].action == WitchStartleHudMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		}
	}
	ui.Footer();
}

bool TankSpawnNoticeMenuKey(int digit) {
	if (g_menuPage != kMenuPageTankSpawnNotice) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kTankSpawnNoticeMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case TankSpawnNoticeMenuAction::ToggleTank:
		TankNoticeToggleTank();
		break;
	case TankSpawnNoticeMenuAction::ToggleHorde:
		TankNoticeToggleHorde();
		break;
	case TankSpawnNoticeMenuAction::AdjustScale:
	case TankSpawnNoticeMenuAction::CycleFont:
		return MenuSelectChoice(digit);
	case TankSpawnNoticeMenuAction::ResetPosition:
		TankNoticeHudResetPos();
		Log("menu: tank notice pos reset");
		break;
	default:
		return true;
	}
	ClampTankNoticeHud();
	SaveSettings();
	const auto tankNotice = TankNoticeMenuState();
	Log("menu: tankNotice=%d hordeNotice=%d ox=%d oy=%d font=%d",
		TankNoticeTankEnabled() ? 1 : 0, TankNoticeHordeEnabled() ? 1 : 0,
		tankNotice.offX, tankNotice.offY, tankNotice.font);
	EngClientCmd("play buttons/button14");
	return true;
}

bool TankSpawnNoticeMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageTankSpawnNotice) return false;
	const auto* selected = MenuRowAt(kTankSpawnNoticeMenuItems, g_menuSub, MenuChoiceDigit());
	if ((selected && selected->action == TankSpawnNoticeMenuAction::CycleFont) || MenuFontAdjustHeld()) {
		TankNoticeSetFont(ClampAdd(TankNoticeMenuState().font, dir * kHudFontStep, kHudFontMin, kHudFontMax));
		TankNoticeHudInvalidateFont();
		ClampTankNoticeHud();
		SaveSettings();
	} else {
		const int scale = ClampAdd(TankNoticeMenuState().scale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		TankNoticeSetScale(HudClampScale(scale));
		SaveSettings();
	}
	return true;
}

void TankSpawnNoticeMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageTankSpawnNotice) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_20479293, L"坦克 / 尸潮出现提示  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_ae84a3c5, L"直接监听 tank_spawn / create_panic_event，不轮询实体"), MenuHintGap());
	const auto hud = TankNoticeMenuState();
	for (int i = MenuRowBegin(kTankSpawnNoticeMenuItems, g_menuSub); i < MenuRowEnd(kTankSpawnNoticeMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kTankSpawnNoticeMenuItems[i].action) {
		case TankSpawnNoticeMenuAction::ToggleTank: {
			const bool enabled = TankNoticeTankEnabled();
			swprintf_s(buf, 192, UiText(UiId::Text_bd20609b, L"[1] 显示坦克出现提示 %s"), MenuOnOff(enabled));
			rowColor = MenuToggleStyle(enabled);
			break;
		}
		case TankSpawnNoticeMenuAction::ToggleHorde: {
			const bool enabled = TankNoticeHordeEnabled();
			swprintf_s(buf, 192, UiText(UiId::Text_75c000da, L"[2] 显示尸潮出现提示 %s"), MenuOnOff(enabled));
			rowColor = MenuToggleStyle(enabled);
			break;
		}
		case TankSpawnNoticeMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_164c26c2, L"[3] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
				hud.scale, hud.font);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TankSpawnNoticeMenuAction::CycleFont:
			swprintf_s(buf, _countof(buf), UiText(UiId::Text_10c14e0c, L"[4] 字号 【%d】"), hud.font);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TankSpawnNoticeMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_97117c07, L"[5] 复位位置（上中）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kTankSpawnNoticeMenuItems[i].action == TankSpawnNoticeMenuAction::ToggleHorde) {
			y = SurfWrapDesign(y - 4, ui.cHudOff, UiText(UiId::Text_1d6fd5c2, L"    仅 Director/Panic Event；不包含胆汁吸引等所有尸潮"), MenuHintGap());
		} else if (kTankSpawnNoticeMenuItems[i].action == TankSpawnNoticeMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		}
	}
	ui.Footer();
}

bool TankRockNoticeMenuKey(int digit) {
	if (g_menuPage != kMenuPageTankRockNotice) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kTankRockNoticeMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case TankRockNoticeMenuAction::Toggle:
		g_optTankRockNotice = !g_optTankRockNotice;
		if (!g_optTankRockNotice) TankRockNoticeClear();
		break;
	case TankRockNoticeMenuAction::CycleDuration:
	case TankRockNoticeMenuAction::AdjustScale:
	case TankRockNoticeMenuAction::CycleFont:
		return MenuSelectChoice(digit);
	case TankRockNoticeMenuAction::ResetPosition:
		TankRockNoticeHudResetPos();
		Log("menu: tank rock notice pos reset");
		break;
	default:
		return true;
	}
	ClampTankRockNoticeHud();
	SaveSettings();
	Log("menu: tankRockNotice=%d ms=%d ox=%d oy=%d font=%d",
		g_optTankRockNotice ? 1 : 0, g_tankRockNoticeMs,
		g_tankRockNoticeHudOffX, g_tankRockNoticeHudOffY, g_tankRockNoticeHudFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool TankRockNoticeMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageTankRockNotice) return false;
	const auto* selected = MenuRowAt(kTankRockNoticeMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == TankRockNoticeMenuAction::CycleDuration) {
		constexpr int durations[] = {1200, 1800, 2200, 2800, 3500};
		int index = 2;
		for (int i = 0; i < (int)_countof(durations); ++i)
			if (durations[i] == g_tankRockNoticeMs) index = i;
		g_tankRockNoticeMs = durations[MenuCycleWrap(index, 0, (int)_countof(durations) - 1, dir)];
		SaveSettings();
	} else if ((selected && selected->action == TankRockNoticeMenuAction::CycleFont) || MenuFontAdjustHeld()) {
		g_tankRockNoticeHudFont = ClampAdd(g_tankRockNoticeHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		TankRockNoticeHudInvalidateFont();
		ClampTankRockNoticeHud();
		SaveSettings();
	} else MenuBumpHudScale(g_tankRockNoticeHudScale, dir * kHudScaleStep);
	return true;
}

void TankRockNoticeMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageTankRockNotice) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_3494d809, L"Tank 举石预警 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
		UiText(UiId::Text_ab389b32, L"举石起手出凭证条；多 Tank 各一条。低抛为 E砖，单手快丢为 右键砖，双手慢丢为 R砖。"), MenuHintGap());
	y = SurfWrapDesign(y, ui.cMuted,
		UiText(UiId::Text_28bf42c7, L"砸中按扔者灭；不扫石头实体。"), MenuHintGap());
	for (int i = MenuRowBegin(kTankRockNoticeMenuItems, g_menuSub); i < MenuRowEnd(kTankRockNoticeMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kTankRockNoticeMenuItems[i].action) {
		case TankRockNoticeMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_de549a32, L"[1] 显示 Tank 举石预警 %s"), MenuOnOff(g_optTankRockNotice));
			rowColor = MenuToggleStyle(g_optTankRockNotice);
			break;
		case TankRockNoticeMenuAction::CycleDuration:
			swprintf_s(buf, 192, UiText(UiId::Text_24c6e28a, L"[2] 显示时长 【%d ms】"), g_tankRockNoticeMs);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TankRockNoticeMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_164c26c2, L"[3] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
				g_tankRockNoticeHudScale, g_tankRockNoticeHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TankRockNoticeMenuAction::CycleFont:
			swprintf_s(buf, _countof(buf), UiText(UiId::Text_10c14e0c, L"[4] 字号 【%d】"), g_tankRockNoticeHudFont);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TankRockNoticeMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_97117c07, L"[5] 复位位置（上中）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kTankRockNoticeMenuItems[i].action == TankRockNoticeMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		}
	}
	ui.Footer();
}
