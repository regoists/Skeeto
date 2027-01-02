#include "menu/pages/skeeto_si_warning_hud_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/world.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "clientux/listen/skeeto_silent_si.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"

static void SiWarningHudResetPos() {
	g_siWarnAbs = false;
	g_siWarnAlign = 4;
	g_siWarnOffX = 0;
	g_siWarnOffY = 72;
}

bool SiWarningHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageSiWarningHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const SiWarningMenuItem* item = MenuRowAt(kSiWarningMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case SiWarningMenuAction::ToggleSpawn:
		g_optClientSiSpawnHud = !g_optClientSiSpawnHud;
		break;
	case SiWarningMenuAction::ToggleProximity:
		g_optClientSiProximityHud = !g_optClientSiProximityHud;
		break;
	case SiWarningMenuAction::CycleStyle:
		return MenuSelectChoice(digit);
	case SiWarningMenuAction::AdjustSize:
		return MenuSelectChoice(digit);
	case SiWarningMenuAction::ResetPosition:
		SiWarningHudResetPos();
		break;
	default:
		return true;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool SiWarningHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageSiWarningHud) return false;
	const auto* selected = MenuRowAt(kSiWarningMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == SiWarningMenuAction::CycleStyle) {
		g_siWarnStyle = g_siWarnStyle ? 0 : 1;
		SaveSettings();
		return true;
	}
	MenuBumpHudScale(g_siWarnScale, dir * kHudScaleStep);
	return true;
}

void SiWarningHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSiWarningHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_5d3e771d, L"特感预警 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, ui.cHint,
	    UiText(UiId::Text_f06d5041,
	        L"必须先开启“大幅降低无声特感发生的概率”；本 HUD 才会工作。可调整整体位置和大小。"));
	for (int i = MenuRowBegin(kSiWarningMenuItems, g_menuSub); i < MenuRowEnd(kSiWarningMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		const SiWarningMenuAction action = kSiWarningMenuItems[i].action;
		const int y = action == SiWarningMenuAction::ResetPosition ? 242 : 82 + i * 32;
		MenuRowStyle rowColor = ui.cText;
		switch (action) {
		case SiWarningMenuAction::ToggleSpawn:
			swprintf_s(buf, 192, UiText(UiId::Text_488f3fb2, L"[1] 特感出生提示 HUD %s"),
			    MenuOnOff(g_optClientSiSpawnHud));
			rowColor = MenuToggleStyle(g_optClientSiSpawnHud);
			break;
		case SiWarningMenuAction::ToggleProximity:
			swprintf_s(buf, 192, UiText(UiId::Text_70c4b307, L"[2] 特感近身提示 HUD %s"),
			    MenuOnOff(g_optClientSiProximityHud));
			rowColor = MenuToggleStyle(g_optClientSiProximityHud);
			break;
		case SiWarningMenuAction::CycleStyle:
			swprintf_s(buf, 192, UiText(UiId::SiWarningStyleLabel, L"[3] 样式 【%s】"),
			    g_siWarnStyle ? UiText(UiId::SiWarningStyleIcon, L"透明图标")
			                  : UiText(UiId::SiWarningStyleText, L"文字"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case SiWarningMenuAction::AdjustSize:
			swprintf_s(buf, 192, UiText(UiId::Text_4b2413bb, L"[4] 整体大小 【%d%%】  `-`/`=`"), g_siWarnScale);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case SiWarningMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_96a4811a, L"[5] 复位位置（上中）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
	}
	ui.Line(210, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
	ui.Footer();
}
