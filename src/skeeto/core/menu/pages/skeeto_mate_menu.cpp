#include "hud/world/skeeto_rescue_notice.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/pages/skeeto_mate_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/team.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/team/skeeto_mate_alert_externs.h"
#include "hud/team/skeeto_mate_alert.h"
#include "hud/satellite/skeeto_hud.h"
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

void MateAlertHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageMateLast && g_menuPage != kMenuPageMateLow && g_menuPage != kMenuPageMateSave)
		return;
	const bool last = g_menuPage == kMenuPageMateLast;
	const bool low = g_menuPage == kMenuPageMateLow;
	const int kind = last ? 0 : (low ? 1 : 2);
	const bool on = last ? g_optMateLastLife : (low ? g_optMateLowHp : g_optMateSave);
	const int sc = g_matePlace[kind].scale;
	const wchar_t* title = last ? UiText(UiId::Text_c150da48, L"队友黑白状态提示HUD")
	                            : (low ? UiText(UiId::Text_6a1dc3d0, L"队友低血量提示HUD")
	                                   : UiText(UiId::Text_506eec02, L"关键保护提示HUD"));
	const wchar_t* hint =
	    last ? UiText(UiId::Text_c16ff500, L"队友进入黑白后显示约 5 秒，不是常驻。多名队友同时触发时往下排。")
	         : (low ? UiText(UiId::Text_a2995727,
	                      L"血量持续在 39 及以下约 10 秒才提示，刚掉血不弹。倒地和自己不提示。")
	                : UiText(UiId::Text_ea164045, L"队友救起自己或解除自己被控时显示约 5 秒。"));
	wchar_t buf[192]{};
	swprintf_s(buf, 192, L"%s  v%s", title, SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, hint, MenuHintGap());
	for (int i = MenuRowBegin(kMateAlertMenuItems, g_menuSub); i < MenuRowEnd(kMateAlertMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kMateAlertMenuItems[i].action) {
		case MateAlertMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_f9625b9e, L"[1] 显示%s %s"), title, MenuOnOff(on));
			rowColor = MenuToggleStyle(on);
			break;
		case MateAlertMenuAction::ToggleTexture:
			swprintf_s(buf, _countof(buf), UiText(UiId::MateAlertStyle, L"[2] 显示样式 【%s】"),
			    g_mateAlertTexture[kind] ? UiText(UiId::MateAlertStyleTexture, L"贴图")
			                             : UiText(UiId::MateAlertStyleDraw, L"游戏内绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case MateAlertMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_be32b066, L"[2] 整体 【%d%%】  `-`/`=`"), sc);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case MateAlertMenuAction::ResetPosition:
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
		if (kMateAlertMenuItems[i].action == MateAlertMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		}
	}
	ui.Footer();
}
