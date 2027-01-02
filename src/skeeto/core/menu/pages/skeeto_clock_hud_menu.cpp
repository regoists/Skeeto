#include "menu/pages/skeeto_clock_hud_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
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
		case ClockHudEdit::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_38900053, L"[1] 显示世界时间 %s"), MenuOnOff(g_clockHud.enabled));
			rowColor = MenuToggleStyle(g_clockHud.enabled);
			break;
		case ClockHudEdit::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+Ctrl+`-`/`=`"),
				g_clockHud.scale, g_clockHud.font);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ClockHudEdit::ToggleTexture:
			swprintf_s(buf, _countof(buf), UiText(UiId::MateAlertStyle, L"[2] 显示样式 【%s】"),
				g_clockHud.texture ? UiText(UiId::MateAlertStyleTexture, L"贴图")
					: UiText(UiId::MateAlertStyleDraw, L"游戏内绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case ClockHudEdit::ResetPosition:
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
		if (kClockHudMenuItems[i].action == ClockHudEdit::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff, UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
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
	if (item->action == ClockHudEdit::AdjustScale || item->action == ClockHudEdit::ToggleTexture)
		return MenuSelectChoice(digit);
	ClockHudApplyEdit(item->action, 0);
	SaveSettings();
	Log("menu: clock=%d align=%d ox=%d oy=%d font=%d",
		g_clockHud.enabled ? 1 : 0, g_clockHud.align, g_clockHud.x, g_clockHud.y, g_clockHud.font);
	EngClientCmd("play buttons/button14");
	return true;
}

bool ClockHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageWorldClock) return false;
	const auto* selected = MenuRowAt(kClockHudMenuItems, g_menuSub, MenuChoiceDigit());
	const auto edit = selected && selected->action == ClockHudEdit::ToggleTexture
		? ClockHudEdit::ToggleTexture
		: MenuFontAdjustHeld() ? ClockHudEdit::AdjustFont : ClockHudEdit::AdjustScale;
	ClockHudApplyEdit(edit, dir);
	SaveSettings();
	if (edit == ClockHudEdit::AdjustFont) {
		Log("menu: clockFont=%d", g_clockHud.font);
		EngClientCmd("play buttons/button14");
	}
	return true;
}
