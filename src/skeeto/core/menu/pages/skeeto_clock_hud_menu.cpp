#include "menu/pages/skeeto_clock_hud_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "hud/satellite/skeeto_clock_hud.h"
#include "hud/satellite/skeeto_clock_hud_externs.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "skeeto_version.generated.h"

// Share the action order with hit testing, pagination and discovery.
void ClockHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageWorldClock) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_6d47e392, L"世界时间  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_adffff69, L"本机本地时间，不是游戏内时间"), MenuHintGap());
	for (int i = MenuRowBegin(kClockHudMenuItems, g_menuSub); i < MenuRowEnd(kClockHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kClockHudMenuItems[i].action) {
		case ClockHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_38900053, L"[1] 显示世界时间 %s"), MenuOnOff(g_optClock));
			rowColor = MenuToggleStyle(g_optClock);
			break;
		case ClockHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+Ctrl+`-`/`=`"),
				g_clockScale, g_clockFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ClockHudMenuAction::ToggleTexture:
			swprintf_s(buf, _countof(buf), UiText(UiId::MateAlertStyle, L"[2] 显示样式 【%s】"),
				g_clockTexture ? UiText(UiId::MateAlertStyleTexture, L"贴图")
					: UiText(UiId::MateAlertStyleDraw, L"游戏内绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case ClockHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cHint;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kClockHudMenuItems[i].action == ClockHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff, UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}

static void ClockHudMenuAdjustFont(int delta) {
	g_clockFont += delta;
	ClampClockHud();
	ClockInvalidateFont();
	SaveSettings();
	Log("menu: clockFont=%d", g_clockFont);
	EngClientCmd("play buttons/button14");
}

bool ClockHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageWorldClock) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ClockHudMenuItem* item = MenuRowAt(kClockHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ClockHudMenuAction::Toggle:
		g_optClock = !g_optClock;
		break;
	case ClockHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case ClockHudMenuAction::ToggleTexture:
		return MenuSelectChoice(digit);
	case ClockHudMenuAction::ResetPosition:
		ClockResetPos();
		break;
	default:
		return false;
	}
	ClampClockHud();
	SaveSettings();
	Log("menu: clock=%d align=%d ox=%d oy=%d font=%d",
		g_optClock ? 1 : 0, g_clockAlign, g_clockOffX, g_clockOffY, g_clockFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool ClockHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageWorldClock) return false;
	const auto* selected = MenuRowAt(kClockHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == ClockHudMenuAction::ToggleTexture) {
		g_clockTexture = !g_clockTexture;
		SaveSettings();
		return true;
	}
	if (MenuFontAdjustHeld()) ClockHudMenuAdjustFont(dir * kHudFontStep);
	else {
		g_clockScale = ClampAdd(g_clockScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_clockScale = HudClampScale(g_clockScale);
		SaveSettings();
	}
	return true;
}
