#include "menu/pages/skeeto_world_notice_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/world/skeeto_finale_rescue_hud.h"
#include "hud/world/skeeto_director_phase_hud.h"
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

bool FinaleHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageFinaleHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const PosScaleHudMenuItem* item = MenuRowAt(kFinaleHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case PosScaleHudMenuAction::Toggle:
		FinaleRescueHudToggle();
		break;
	case PosScaleHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case PosScaleHudMenuAction::ResetPosition:
		FinaleHudResetPos();
		break;
	default:
		return false;
	}
	ClampFinaleHud();
	SaveSettings();
	Log("menu: finaleHud=%d ox=%d oy=%d font=%d",
		g_optFinaleRescueHud ? 1 : 0, g_finaleHudOffX, g_finaleHudOffY, g_finaleHudFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool FinaleHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageFinaleHud) return false;
	FinaleHudAdjustSize(dir, MenuFontAdjustHeld());
	SaveSettings();
	return true;
}

void FinaleHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageFinaleHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_ad2a7118, L"终局救援阶段 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_f66a5bc2, L"终局阶段计时与已发生的坦克事件，平时不显示；不预测下一波"), MenuHintGap());
	for (int i = MenuRowBegin(kFinaleHudMenuItems, g_menuSub); i < MenuRowEnd(kFinaleHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kFinaleHudMenuItems[i].action) {
		case PosScaleHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_9a5fc7f1, L"[1] 显示终局救援阶段 HUD %s"), MenuOnOff(g_optFinaleRescueHud));
			rowColor = MenuToggleStyle(g_optFinaleRescueHud);
			break;
		case PosScaleHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
				g_finaleHudScale, g_finaleHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case PosScaleHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_92ad7249, L"[3] 复位位置（上中）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kFinaleHudMenuItems[i].action == PosScaleHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff, UiText(UiId::Text_071c202e, L"    关闭后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}

bool DirectorHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageDirectorHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kDirectorHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case DirectorHudMenuAction::Toggle:
		g_optCustomDirectorHud = !g_optCustomDirectorHud;
		Log("menu: customDirectorHud=%d", g_optCustomDirectorHud ? 1 : 0);
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	case DirectorHudMenuAction::ResetPosition:
		DirHudResetPos();
		SaveSettings();
		Log("menu: dirhud pos reset");
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return true;
	}
}

bool DirectorHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageDirectorHud) return false;
	if (MenuFontAdjustHeld()) {
		g_dirHudFont = ClampAdd(g_dirHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		g_dirFont = 0;
		HudClampFont(&g_dirHudFont);
		SaveSettings();
	} else MenuBumpHudScale(g_dirHudScale, dir * kHudScaleStep);
	return true;
}

void DirectorHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageDirectorHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_1cd2b4f4, L"导演压力 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_d7d6edab, L"按玩家槽画压力柱。阶段名读取与原版导演 HUD 相同的导演节奏，不用压力值猜测"), MenuHintGap());
	for (int i = MenuRowBegin(kDirectorHudMenuItems, g_menuSub); i < MenuRowEnd(kDirectorHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kDirectorHudMenuItems[i].action) {
		case DirectorHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_363934ad, L"[1] 显示导演压力 HUD %s"), MenuOnOff(g_optCustomDirectorHud));
			rowColor = MenuToggleStyle(g_optCustomDirectorHud);
			break;
		case DirectorHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[2] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kDirectorHudMenuItems[i].action == DirectorHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff, UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
			y = SurfWrapDesign(y, ui.cMuted, UiText(UiId::Text_a0a1923a, L"    战斗增强与视听优化里的「原版导演HUD」是另一套，互不影响"), MenuHintGap());
			swprintf_s(buf, 192, UiText(UiId::Text_9b0dc29a, L"整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
				g_dirHudScale, g_dirHudFont);
			ui.Line(y, ui.cAdjust, buf);
			y += lh + 12;
		}
	}
	ui.Footer();
}

bool DirectorPhaseHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageDirectorPhaseHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kDirectorPhaseHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case DirectorPhaseHudMenuAction::Toggle:
		g_optDirectorPhaseHud = !g_optDirectorPhaseHud;
		DirectorPhaseHudReset();
		break;
	case DirectorPhaseHudMenuAction::CycleMode:
	case DirectorPhaseHudMenuAction::AdjustScale:
	case DirectorPhaseHudMenuAction::CycleFont:
		return MenuSelectChoice(digit);
	case DirectorPhaseHudMenuAction::ResetPosition:
		DirectorPhaseHudResetPos();
		break;
	default:
		return true;
	}
	ClampDirectorPhaseHud();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool DirectorPhaseHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageDirectorPhaseHud) return false;
	const auto* selected = MenuRowAt(kDirectorPhaseHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == DirectorPhaseHudMenuAction::CycleMode) {
		g_dirPhaseHudMode = (g_dirPhaseHudMode == 2) ? 1 : 2;
		SaveSettings();
		return true;
	}
	if ((selected && selected->action == DirectorPhaseHudMenuAction::CycleFont) || MenuFontAdjustHeld()) {
		g_dirPhaseHudFont = ClampAdd(g_dirPhaseHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		DirectorPhaseHudInvalidateFont();
		ClampDirectorPhaseHud();
		SaveSettings();
	} else MenuBumpHudScale(g_dirPhaseHudScale, dir * kHudScaleStep);
	return true;
}

void DirectorPhaseHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageDirectorPhaseHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_762c3409, L"简洁版导演 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
		UiText(UiId::Text_fc21c446, L"阶段名与原版导演 HUD 相同（BUILD_UP / SUSTAIN_PEAK / PEAK_FADE / RELAX），读不到则不显示。"), MenuHintGap());
	for (int i = MenuRowBegin(kDirectorPhaseHudMenuItems, g_menuSub); i < MenuRowEnd(kDirectorPhaseHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kDirectorPhaseHudMenuItems[i].action) {
		case DirectorPhaseHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_acce3606, L"[1] 显示简洁版导演 HUD %s"), MenuOnOff(g_optDirectorPhaseHud));
			rowColor = MenuToggleStyle(g_optDirectorPhaseHud);
			break;
		case DirectorPhaseHudMenuAction::CycleMode:
			swprintf_s(buf, 192, UiText(UiId::Text_450a3afe, L"[2] 显示模式 【%s】"),
				g_dirPhaseHudMode == 2 ? UiText(UiId::Text_743ad478, L"2 常驻显示") : UiText(UiId::Text_4563d3db, L"1 转阶段后 5 秒"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case DirectorPhaseHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_164c26c2, L"[3] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
				g_dirPhaseHudScale, g_dirPhaseHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case DirectorPhaseHudMenuAction::CycleFont:
			swprintf_s(buf, _countof(buf), UiText(UiId::Text_10c14e0c, L"[4] 字号 【%d】"), g_dirPhaseHudFont);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case DirectorPhaseHudMenuAction::ResetPosition:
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
		if (kDirectorPhaseHudMenuItems[i].action == DirectorPhaseHudMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		}
	}
	ui.Footer();
}
