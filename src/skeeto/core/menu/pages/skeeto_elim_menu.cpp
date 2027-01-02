#include "menu/pages/skeeto_elim_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "skeeto_version.generated.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "shared/ui_ids/hud_status.generated.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "hud/satellite/skeeto_elim_persist.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "hud/shared/skeeto_status_fonts.h"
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
	ElimPersistOnModeChange(previous, g_elimMode, g_optElim);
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
		ElimPersistOnHudToggle(g_optElim, g_elimMode);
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

static void ElimHudMarkFontDirty() {
	HudStatusInvalidateFont();
	ClientDmgNumInvalidateFonts();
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
		ElimHudInvalidateSpeedTimerDigits();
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
		ElimHudInvalidateSpeedTimerDigits();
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

void ElimHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageElimHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_08a19485, L"击杀统计 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 52;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kElimHudMenuItems, g_menuSub); i < MenuRowEnd(kElimHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kElimHudMenuItems[i].action) {
		case ElimHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_9014f626, L"[1] 显示击杀 HUD %s"), MenuOnOff(g_optElim));
			rowColor = MenuToggleStyle(g_optElim);
			break;
		case ElimHudMenuAction::CycleMode:
			swprintf_s(buf, 192, UiText(UiId::Text_32ae4c6e, L"[2] 统计模式 【%s】"), ElimHudMenuModeLabel());
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ElimHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_164c26c2, L"[3] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_elimScale, g_elimFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ElimHudMenuAction::CycleLang:
			swprintf_s(buf, 192, UiText(UiId::Text_8787808f, L"[4] 语言 【%s】"),
			    g_elimLang == 2 ? UiText(UiId::LanguageFollow, L"跟随界面")
			                    : (g_elimLang == 1 ? UiText(UiId::LanguageChinese, L"中文")
			                                       : UiText(UiId::LanguageEnglish, L"英文")));
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ElimHudMenuAction::CyclePreset:
			swprintf_s(buf, 192, UiText(UiId::Text_d52dca2c, L"[5] 显示 【%s】"), ElimPresetName());
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case ElimHudMenuAction::OpenLineSettings:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_755ff728, L"[6] 单独开关 【进入设置】"), _TRUNCATE);
			break;
		case ElimHudMenuAction::ResetCounts:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_60bfbf12, L"[7] 清零当前计数"), _TRUNCATE);
			break;
		case ElimHudMenuAction::CycleNumStyle:
			swprintf_s(buf, 192, UiText(UiId::Text_37102588, L"[8] 数字显示 【%s】"), ElimNumStyleName());
			rowColor = MenuChoiceLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ElimHudMenuAction::ToggleTexture:
			swprintf_s(buf, 192, UiText(UiId::MateAlertStyle, L"[2] 显示样式 【%s】"),
			    g_elimTexture ? UiText(UiId::MateAlertStyleTexture, L"贴图")
			                  : UiText(UiId::MateAlertStyleDraw, L"游戏内绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case ElimHudMenuAction::CycleTankMode:
			swprintf_s(buf, 192, UiText(UiId::ElimTankModeRow, L"[1] Tank计数模式 【%s】"), ElimTankModeName());
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case ElimHudMenuAction::TogglePositionEdit:
			swprintf_s(buf, 192, UiText(UiId::ElimPositionEditRow, L"[2] 调整位置 【%s】"),
			    MenuPositionEditing() ? UiText(UiId::ElimPositionEditOn, L"方向键移动，按 0 结束")
			                          : UiText(UiId::ElimPositionEditOff, L"进入"));
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
		switch (kElimHudMenuItems[i].action) {
		case ElimHudMenuAction::Toggle:
			y = SurfWrapDesign(y, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			break;
		case ElimHudMenuAction::CycleMode:
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_efb06600, L"    章节不重置：回大厅清零"),
			    MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_0894695c, L"    持久化存储：跨地图和游戏重启保留，仅由 [7] 手动清零"),
			    MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::ElimPositionEditHint, L"    左右翻页。进入「调整位置」后，方向键只移动 HUD。"),
			    MenuHintGap());
			break;
		case ElimHudMenuAction::OpenLineSettings:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_918d713b, L"    精简/完整是快捷预设；单独开关可只留某几项"), MenuHintGap());
			break;
		case ElimHudMenuAction::CycleNumStyle:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_647967c8, L"    持久化计数会越攒越大；用缩写可让面板宽度不再随位数变化"),
			    MenuHintGap());
			break;
		default:
			break;
		}
	}
	ui.Footer();
}

void SpeedHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSpeed) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_665ff202, L"速度表  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_cbbcf735, L"本机水平速度，不是垂直速度"), MenuHintGap());
	for (int i = MenuRowBegin(kSpeedMenuItems, g_menuSub); i < MenuRowEnd(kSpeedMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kSpeedMenuItems[i].action) {
		case InstrumentHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_724762d7, L"[1] 显示速度表 %s"), MenuOnOff(g_optSpeed));
			rowColor = MenuToggleStyle(g_optSpeed);
			break;
		case InstrumentHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_speedScale, g_speedFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case InstrumentHudMenuAction::ToggleTexture:
			swprintf_s(buf, _countof(buf), UiText(UiId::MateAlertStyle, L"[2] 显示样式 【%s】"),
			    g_speedTexture ? UiText(UiId::MateAlertStyleTexture, L"贴图")
			                   : UiText(UiId::MateAlertStyleDraw, L"游戏内绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case InstrumentHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kSpeedMenuItems[i].action == InstrumentHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}

void RoundTimerHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageRoundTimer) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_fab7d471, L"局内计时器  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_e17f576e, L"从回合开始计时，不是本机时钟"), MenuHintGap());
	for (int i = MenuRowBegin(kRoundTimerMenuItems, g_menuSub); i < MenuRowEnd(kRoundTimerMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kRoundTimerMenuItems[i].action) {
		case InstrumentHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_4901d872, L"[1] 显示计时器 %s"), MenuOnOff(g_optTimer));
			rowColor = MenuToggleStyle(g_optTimer);
			break;
		case InstrumentHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_9b0dc29a, L"[2] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_timerScale, g_timerFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case InstrumentHudMenuAction::ToggleTexture:
			swprintf_s(buf, _countof(buf), UiText(UiId::MateAlertStyle, L"[2] 显示样式 【%s】"),
			    g_timerTexture ? UiText(UiId::MateAlertStyleTexture, L"贴图")
			                   : UiText(UiId::MateAlertStyleDraw, L"游戏内绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case InstrumentHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (kRoundTimerMenuItems[i].action == InstrumentHudMenuAction::Toggle) {
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		}
	}
	ui.Footer();
}

void ElimHudLinesMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageElimLines) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_8274a558, L"击杀 HUD 单独开关  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	ui.Line(48, ui.cHint, UiText(UiId::Text_8feedcb0, L"关掉的项不画在 HUD 上，计数仍累计。"));
	for (int i = MenuRowBegin(kElimLinesMenuItems, g_menuSub); i < MenuRowEnd(kElimLinesMenuItems, g_menuSub);
	    ++i) {
		const int statLine = kElimLinesMenuItems[i].line;
		const bool on = ElimLineOn(statLine);
		wchar_t row[96]{};
		ElimFormatLine(statLine, row, 96);
		swprintf_s(buf, 192, L"[%d] %s  %s", MenuRowDigit(i), row, MenuOnOff(on));
		ui.Line(72 + i * (MenuDesignLineH() + 10), MenuToggleStyle(on), buf);
	}
	ui.Line(72 + (int)_countof(kElimLinesMenuItems) * (MenuDesignLineH() + 10) + 8, ui.cHint,
	    UiText(UiId::Text_ed168d08, L"    完整/精简预设仍在上一页 [5]"));
	ui.Footer();
}
