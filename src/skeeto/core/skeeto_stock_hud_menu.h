#pragma once
#include "skeeto_interact_scan_menu.h"
#include "skeeto_stock_hud.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool StockHudMenuKey(int digit);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void HideVanillaHudMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageHideVanillaHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_a80afaac, L"隐藏原版 HUD  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	y = SurfWrapDesign(y, cHint, UiText(UiId::Text_bc725cc0, L"按块藏，互不影响。关某一项只把那一块还原"), MenuHintGap());
	y = SurfWrapDesign(y, cMuted, UiText(UiId::Text_cb8bb06b, L"不会藏插件数字菜单（Admin Menu / 投票等）"), MenuHintGap());
	y = SurfWrapDesign(y, cMuted,
		UiText(UiId::Text_66542e2f, L"    纯原版 HUD 也能藏；若仍看得见，进图后关菜单等几秒再试"), MenuHintGap());
	const int lh = MenuDesignLineH();
	for (int i = 0; i < SinglePageMenuItemCount(kHideVanillaHudMenuItems); ++i) {
		const int digit = i + 1;
		COLORREF rowColor = cText;
		switch (kHideVanillaHudMenuItems[i].action) {
		case HideVanillaHudMenuAction::ToggleTeam:
			swprintf_s(buf, 192, UiText(UiId::Text_d85bfc98, L"[1] 队友框 / 血条 %s"), onoff(HudHideOptions().team));
			rowColor = col(HudHideOptions().team);
			break;
		case HideVanillaHudMenuAction::ToggleWep:
			swprintf_s(buf, 192, UiText(UiId::Text_a00ff4f2, L"[2] 武器图标和弹药 %s"), onoff(HudHideOptions().weapon));
			rowColor = col(HudHideOptions().weapon);
			break;
		case HideVanillaHudMenuAction::TogglePickup:
			swprintf_s(buf, 192, UiText(UiId::Text_17b4c466, L"[3] 雷达 / 速度表 / 计时器 %s"), onoff(HudHideOptions().pickup));
			rowColor = col(HudHideOptions().pickup);
			break;
		case HideVanillaHudMenuAction::ToggleProgress:
			swprintf_s(buf, 192, UiText(UiId::Text_8941259e, L"[4] 进度条（治疗/救援/使用） %s"), onoff(HudHideOptions().progress));
			rowColor = col(HudHideOptions().progress);
			break;
		case HideVanillaHudMenuAction::ToggleTips:
			swprintf_s(buf, 192, UiText(UiId::Text_c90536b7, L"[5] 提示条 %s"), onoff(HudHideOptions().tips));
			rowColor = col(HudHideOptions().tips);
			break;
		case HideVanillaHudMenuAction::ToggleAllCore: {
			const bool allOn = HudHideOptions().team && HudHideOptions().weapon && HudHideOptions().pickup;
			swprintf_s(buf, 192, UiText(UiId::Text_22ef69e5, L"[6] 全部%s"),
				allOn ? UiText(UiId::Text_b09cdc0e, L"关闭") : UiText(UiId::Text_08c78382, L"开启"));
			rowColor = col(allOn);
			break;
		}
		default:
			buf[0] = L'\0';
			rowColor = RGB(128, 128, 128);
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh;
		switch (kHideVanillaHudMenuItems[i].action) {
		case HideVanillaHudMenuAction::ToggleTeam:
			y = SurfWrapDesign(y, cMuted, UiText(UiId::Text_3d0700bc, L"    原版左下角自己和队友的血条框"), MenuHintGap());
			break;
		case HideVanillaHudMenuAction::ToggleWep:
			y = SurfWrapDesign(y, cMuted, UiText(UiId::Text_2cf9f641, L"    只藏画面，数字键切枪 / 用道具不受影响"), MenuHintGap());
			break;
		case HideVanillaHudMenuAction::TogglePickup:
			y = SurfWrapDesign(y, cMuted, UiText(UiId::Text_4f6358ab, L"    藏 itempickup 里那一套（拾取提示会一起藏）"), MenuHintGap());
			break;
		case HideVanillaHudMenuAction::ToggleProgress:
			y = SurfWrapDesign(y, cMuted, UiText(UiId::Text_9b135a4f, L"    原版屏幕下方进度条；默认关，不跟 SKT 倒地救援联动"), MenuHintGap());
			break;
		case HideVanillaHudMenuAction::ToggleTips:
			y = SurfWrapDesign(y, cMuted,
				UiText(UiId::Text_ddaf15e1, L"    仅藏操作键位提示/公告/队友危险/离开区域；不含游戏提示（惊扰女巫等），那种请在游戏设置关"),
				MenuHintGap());
			break;
		case HideVanillaHudMenuAction::ToggleAllCore:
			y = SurfWrapDesign(y, cMuted, UiText(UiId::Text_484284f8, L"    只切换前三项；进度条/提示条请单独开"), MenuHintGap());
			break;
		default:
			break;
		}
	}
	footerNav();
}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void EmsHudMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cHudOff, OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageEmsHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_4208449e, L"隐藏 EMS 脚本 HUD  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint, UiText(UiId::Text_da71bd51, L"改版服用 EMS 脚本 HUD 强制画的白字（HudScriptedMode）"), MenuHintGap());
	y = SurfWrapDesign(y, RGB(128, 128, 128), UiText(UiId::Text_02a480fa, L"不含：聊天、投票、Admin 菜单、原版血条/武器、SKT 自绘 HUD"), MenuHintGap());
	for (int i = 0; i < SinglePageMenuItemCount(kEmsHudMenuItems); ++i) {
		const int digit = i + 1;
		COLORREF rowColor = cText;
		switch (kEmsHudMenuItems[i].action) {
		case EmsHudMenuAction::ToggleHideScript:
			swprintf_s(buf, 192, UiText(UiId::Text_d7673bf6, L"[1] 隐藏 EMS 脚本 HUD %s"), onoff(HudHideOptions().script));
			rowColor = col(HudHideOptions().script);
			break;
		default:
			buf[0] = L'\0';
			rowColor = RGB(128, 128, 128);
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
		if (kEmsHudMenuItems[i].action == EmsHudMenuAction::ToggleHideScript)
			y = SurfWrapDesign(y - 4, cHudOff, UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
	}
	footerNav();
}