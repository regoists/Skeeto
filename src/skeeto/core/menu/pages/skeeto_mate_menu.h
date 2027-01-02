#pragma once
#include "hud/satellite/skeeto_hud.h"
#include "hud/team/skeeto_mate_alert.h"
#include "hud/team/skeeto_mate_alert_externs.h"
#include "menu/shell/skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/team.generated.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

enum class MateAlertMenuAction : unsigned char { Toggle, ToggleTexture, AdjustScale, ResetPosition };
struct MateAlertMenuItem { MateAlertMenuAction action; };
inline constexpr MateAlertMenuItem kMateAlertMenuItems[] = {
	{MateAlertMenuAction::Toggle}, {MateAlertMenuAction::ToggleTexture}, {MateAlertMenuAction::AdjustScale}, {MateAlertMenuAction::ResetPosition},
};


template <class Line, class Rule, class Footer>
void MateAlertHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageMateLast && g_menuPage != kMenuPageMateLow && g_menuPage != kMenuPageMateSave) return;
	const bool last = g_menuPage == kMenuPageMateLast;
	const bool low = g_menuPage == kMenuPageMateLow;
	const int kind = last ? 0 : (low ? 1 : 2);
	const bool on = last ? g_optMateLastLife : (low ? g_optMateLowHp : g_optMateSave);
	const int sc = g_matePlace[kind].scale;
	const wchar_t* title = last ? UiText(UiId::Text_c150da48, L"队友黑白状态提示HUD") : (low ? UiText(UiId::Text_6a1dc3d0, L"队友低血量提示HUD") : UiText(UiId::Text_506eec02, L"关键保护提示HUD"));
	const wchar_t* hint = last
		? UiText(UiId::Text_c16ff500, L"队友进入黑白后显示约 5 秒，不是常驻。多名队友同时触发时往下排。")
		: (low ? UiText(UiId::Text_a2995727, L"血量持续在 39 及以下约 10 秒才提示，刚掉血不弹。倒地和自己不提示。")
			: UiText(UiId::Text_ea164045, L"队友救起自己或解除自己被控时显示约 5 秒。"));
	wchar_t buf[192]{};
	swprintf_s(buf, 192, L"%s  v%s", title, SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint, hint, MenuHintGap());
	for (int i = MenuRowBegin(kMateAlertMenuItems, g_menuSub); i < MenuRowEnd(kMateAlertMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = cText;
		switch (kMateAlertMenuItems[i].action) {
		case MateAlertMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_f9625b9e, L"[1] 显示%s %s"), title, MenuOnOff(on));
			rowColor = MenuToggleStyle(on);
			break;
		case MateAlertMenuAction::ToggleTexture:
			swprintf_s(buf, _countof(buf), UiText(UiId::MateAlertStyle, L"[2] 显示样式 【%s】"),
				g_mateAlertTexture[kind] ? UiText(UiId::MateAlertStyleTexture, L"贴图")
					: UiText(UiId::MateAlertStyleDraw, L"游戏内绘制"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, cAdjust);
			break;
		case MateAlertMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_be32b066, L"[2] 整体 【%d%%】  `-`/`=`"), sc);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), cAdjust);
			break;
		case MateAlertMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_f7cd8255, L"[3] 复位位置"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = cHint;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
		if (kMateAlertMenuItems[i].action == MateAlertMenuAction::AdjustScale) {
			line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 4;
		}
	}
	footer();
}

bool MateAlertHudMenuKey(int digit);
bool MateAlertHudMenuAdjust(int dir);