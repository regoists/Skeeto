#include "menu/pages/skeeto_tongue_cut_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "clientux/system/skeeto_tongue_cut.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/combat.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_commands.h"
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

void TongueCutHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageTongueCutHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::TongueCutSetupTitle, L"砍舌提示 HUD 设置  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::TongueCutSetupHint,
	        L"打开本页时循环预览「准备 → 砍！/躲！ → 结果」。文字随手持武器自动切换。"),
	    MenuHintGap());
	y += 4;
	for (int i = MenuRowBegin(kTongueCutHudMenuItems, g_menuSub); i < MenuRowEnd(kTongueCutHudMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kTongueCutHudMenuItems[i].action) {
		case TongueCutHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::TongueCutToggle, L"[1] 砍舌提示 HUD %s"),
			    MenuOnOff(g_optClientTongueCutHud));
			rowColor = MenuToggleStyle(g_optClientTongueCutHud);
			break;
		case TongueCutHudMenuAction::ToggleReady:
			swprintf_s(buf, 192, UiText(UiId::TongueCutReadyRow, L"[2] 准备提示与倒计时条 %s"),
			    MenuOnOff(g_tongueCutReady));
			rowColor = MenuToggleStyle(g_tongueCutReady);
			break;
		case TongueCutHudMenuAction::ToggleResult:
			swprintf_s(buf, 192, UiText(UiId::TongueCutResultRow, L"[3] 结果反馈（砍断 / 被拉 / 躲开了） %s"),
			    MenuOnOff(g_tongueCutResult));
			rowColor = MenuToggleStyle(g_tongueCutResult);
			break;
		case TongueCutHudMenuAction::ToggleNetComp:
			swprintf_s(buf, 192, UiText(UiId::TongueCutNetCompRow, L"[4] 自动延迟补偿 %s"),
			    MenuOnOff(g_tongueCutNetComp));
			rowColor = MenuToggleStyle(g_tongueCutNetComp);
			break;
		case TongueCutHudMenuAction::SelectAdjOffset:
			swprintf_s(buf, 192, UiText(UiId::TongueCutOffsetRow, L"[5] %s手动偏移 【%+d ms】"), L"",
			    g_tongueCutOffsetMs);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TongueCutHudMenuAction::SelectAdjFlash:
			swprintf_s(buf, 192, UiText(UiId::TongueCutFlashRow, L"[6] %s「砍！」/「躲！」显示时长 【%d ms】"), L"",
			    g_tongueCutFlashMs);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TongueCutHudMenuAction::CycleStyle:
			swprintf_s(buf, 192, UiText(UiId::TongueCutStyleRow, L"[7] 样式 【%s】"),
			    g_tongueCutStyle ? UiText(UiId::SiWarningStyleIcon, L"透明图标")
			                     : UiText(UiId::SiWarningStyleText, L"文字"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TongueCutHudMenuAction::SelectAdjScale:
			swprintf_s(buf, 192, UiText(UiId::TongueCutScaleRow, L"[8] %s整体大小 【%d%%】"), L"",
			    g_tongueCutScale);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TongueCutHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::TongueCutResetRow, L"[9] 复位位置（上中）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
		switch (kTongueCutHudMenuItems[i].action) {
		case TongueCutHudMenuAction::Toggle:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::TongueCutToggleHint,
			        L"    舌头锁定自己就提示，不看武器：小刀/砍刀/消防斧/武士刀/撬棍显示「砍！」，其它武器显示「舌头锁定 / 躲！」。"),
			    MenuHintGap());
			break;
		case TongueCutHudMenuAction::ToggleReady:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::TongueCutReadyHint,
			        L"    被锁定时显示琥珀色标识和倒计时条，条走空就是挥刀 / 躲避时刻；关闭则只闪提示字。"),
			    MenuHintGap());
			break;
		case TongueCutHudMenuAction::ToggleNetComp:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::TongueCutNetCompHint,
			        L"    提示提前「插值 lerp + 延迟 ping」，每次计时开始取一次。自开房 ping 接近 0；补偿公式待实测校准。"),
			    MenuHintGap());
			break;
		case TongueCutHudMenuAction::SelectAdjOffset:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::TongueCutOffsetHint,
			        L"    正数提前、负数推后。按 5 / 6 / 8 选中项目，再用 - / + 调节。"),
			    MenuHintGap());
			break;
		case TongueCutHudMenuAction::SelectAdjScale:
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh;
			break;
		default:
			break;
		}
	}
	ui.Footer();
}
