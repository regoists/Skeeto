#pragma once
#include "hud/satellite/skeeto_hud.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "menu/shell/skeeto_menu_page.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/hud.generated.h"
#include "skeeto_version.generated.h"
#include <Windows.h>

enum class AmmoGfxHudMenuAction : unsigned char { CycleStyle, AdjustScale, PosOrReset };
struct AmmoGfxHudMenuItem { AmmoGfxHudMenuAction action; };
inline constexpr AmmoGfxHudMenuItem kAmmoGfxHudMenuItems[] = {
	{AmmoGfxHudMenuAction::CycleStyle}, {AmmoGfxHudMenuAction::AdjustScale}, {AmmoGfxHudMenuAction::PosOrReset},
};

enum class UpgradeAmmoHudMenuAction : unsigned char { Toggle, AdjustScale, ResetPosition };
struct UpgradeAmmoHudMenuItem {
	UpgradeAmmoHudMenuAction action;
	UiToken label;
	const wchar_t* chinese;
	bool UpgradeAmmoHudSettings::*option;
};
inline constexpr UpgradeAmmoHudMenuItem kUpgradeAmmoHudMenuItems[] = {
	{UpgradeAmmoHudMenuAction::Toggle, UiId::Text_65bd37b1, L"[1] 显示高爆弹 / 燃烧弹 / 激光 HUD %s", &UpgradeAmmoHudSettings::enabled},
	{UpgradeAmmoHudMenuAction::Toggle, UiId::UpgradeAmmoExplosive, L"[2] 显示高爆弹 %s", &UpgradeAmmoHudSettings::explosive},
	{UpgradeAmmoHudMenuAction::Toggle, UiId::UpgradeAmmoIncendiary, L"[3] 显示燃烧弹 %s", &UpgradeAmmoHudSettings::incendiary},
	{UpgradeAmmoHudMenuAction::Toggle, UiId::UpgradeAmmoLaser, L"[4] 显示激光瞄准器 %s", &UpgradeAmmoHudSettings::laser},
	{UpgradeAmmoHudMenuAction::AdjustScale, UiId::Text_0b10195e, L"[5] 整体 【%d%%】  `-`/`=`", nullptr},
	{UpgradeAmmoHudMenuAction::ResetPosition, UiId::Text_93260568, L"[6] 复位位置（准星左下方）", nullptr},
};


template <class Line, class Rule, class Footer>
void AmmoGfxHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cMuted, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageAmmoGfxHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, L"%s  v%s", UiText(UiId::AmmoGfxHudName, L"图形化弹药显示 HUD"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint, UiText(UiId::AmmoGfxHudHint, L"分段格 / 直线条；与额外弹药数字 HUD 互不影响"), MenuHintGap());
	for (int i = MenuRowBegin(kAmmoGfxHudMenuItems, g_menuSub); i < MenuRowEnd(kAmmoGfxHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = cText;
		switch (kAmmoGfxHudMenuItems[i].action) {
		case AmmoGfxHudMenuAction::CycleStyle: {
			const wchar_t* styleName = UiText(UiId::AmmoGfxModeOff, L"关");
			if (g_ammoGauge.style == 1) styleName = UiText(UiId::AmmoGfxModeSeg, L"分段格");
			else if (g_ammoGauge.style == 3) styleName = UiText(UiId::AmmoGfxModeBar, L"直线条");
			swprintf_s(buf, 192, UiText(UiId::AmmoGfxModeRow, L"[1] 样式 [%s]"), styleName);
			rowColor = MenuToggleStyle(g_ammoGauge.style != 0);
			break;
		}
		case AmmoGfxHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::AmmoGfxScaleRow, L"[2] 大小 [%d%%]"), g_ammoGauge.scale);
			rowColor = cAdjust;
			break;
		case AmmoGfxHudMenuAction::PosOrReset:
			if (g_ammoGauge.style == 1) {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::AmmoGfxSegResetPos, L"[3] 复位位置"), _TRUNCATE);
			} else if (g_ammoGauge.style == 3) {
				const wchar_t* posName = UiText(UiId::AmmoGfxPosRight, L"右");
				if (g_ammoGauge.position == 0) posName = UiText(UiId::AmmoGfxPosUp, L"上");
				else if (g_ammoGauge.position == 1) posName = UiText(UiId::AmmoGfxPosDown, L"下");
				else if (g_ammoGauge.position == 2) posName = UiText(UiId::AmmoGfxPosLeft, L"左");
				swprintf_s(buf, 192, UiText(UiId::AmmoGfxPosRow, L"[3] 方位 [%s]"), posName);
			} else {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::AmmoGfxNeedStyle, L"[3] 先选择分段格或直线条"), _TRUNCATE);
				rowColor = cMuted;
			}
			break;
		default:
			buf[0] = L'\0';
			rowColor = cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		const auto action = kAmmoGfxHudMenuItems[i].action;
		if (action == AmmoGfxHudMenuAction::CycleStyle || action == AmmoGfxHudMenuAction::AdjustScale
			|| (action == AmmoGfxHudMenuAction::PosOrReset && g_ammoGauge.style == 3))
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, cAdjust);
		line(y, rowColor, buf);
		y += lh + 4;
		switch (kAmmoGfxHudMenuItems[i].action) {
		case AmmoGfxHudMenuAction::CycleStyle:
			y = SurfWrapDesign(y - 4, cMuted, UiText(UiId::AmmoGfxModeHint, L"    直线条：实心槽+填充+光标；分段格：白/黄/红阶跃"), MenuHintGap());
			break;
		case AmmoGfxHudMenuAction::PosOrReset:
			if (g_ammoGauge.style == 1) {
				line(y, RGB(180, 220, 255), UiText(UiId::AmmoGfxSegMoveHint, L"    方向键自由挪位置（按住 Shift 大步）"));
				y += lh + 12;
			} else if (g_ammoGauge.style == 3) {
				y = SurfWrapDesign(y - 4, cMuted, UiText(UiId::AmmoGfxPosHint, L"    默认准星右侧；右侧从上到下减少"), MenuHintGap());
			} else {
				y = SurfWrapDesign(y - 4, cMuted, UiText(UiId::AmmoGfxNeedStyle, L"    先选择分段格或直线条；关闭时不绘制"), MenuHintGap());
			}
			break;
		default:
			break;
		}
	}
	footer();
}

template <class Line, class Rule, class Footer>
void UpgradeAmmoHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageUpgradeAmmoHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_4cf125a1, L"高爆弹 / 燃烧弹 / 激光 HUD  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, cHint,
		UiText(UiId::Text_c4a7ca12, L"总开关控制整组显示，关闭后保留下方各项选择。特殊弹药图标旁显示剩余发数，打完后图标消失。"), MenuHintGap());
	for (int i = MenuRowBegin(kUpgradeAmmoHudMenuItems, g_menuSub); i < MenuRowEnd(kUpgradeAmmoHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = cText;
		const auto& row = kUpgradeAmmoHudMenuItems[i];
		const auto* label = UiText(row.label, row.chinese);
		switch (row.action) {
		case UpgradeAmmoHudMenuAction::Toggle: {
			const bool enabled = g_upgradeAmmoHud.*row.option;
			swprintf_s(buf, 192, label, MenuOnOff(enabled));
			rowColor = MenuToggleStyle(enabled);
			break;
		}
		case UpgradeAmmoHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, label, g_upgradeAmmoHudScale);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, cAdjust);
			break;
		case UpgradeAmmoHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), label, _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = cHint;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
		if (row.action == UpgradeAmmoHudMenuAction::AdjustScale) {
			line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh;
		}
	}
	footer();
}

bool AmmoHudMenuKey(int digit);
bool AmmoHudMenuAdjust(int dir);

// WAVE4
enum class ExtraAmmoHudMenuAction : unsigned char {
	Toggle, ToggleClipOnly, ToggleSecClip, AdjustScale, ResetPosition,
};
struct ExtraAmmoHudMenuItem { ExtraAmmoHudMenuAction action; };
inline constexpr ExtraAmmoHudMenuItem kExtraAmmoHudMenuItems[] = {
	{ExtraAmmoHudMenuAction::Toggle}, {ExtraAmmoHudMenuAction::ToggleClipOnly},
	{ExtraAmmoHudMenuAction::ToggleSecClip}, {ExtraAmmoHudMenuAction::AdjustScale},
	{ExtraAmmoHudMenuAction::ResetPosition},
};


template <class Line, class Rule, class Footer>
void ExtraAmmoHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cMuted, COLORREF cHudOff, COLORREF cAdjust) {
	if (g_menuPage != kMenuPageExtraAmmoHud) return;
	wchar_t buf[192]{};
		swprintf_s(buf, 192, UiText(UiId::Text_f6a1e46d, L"额外的主武器子弹数HUD  v%s"), SKEETO_VERSION_W);
		line(10, cTitle, buf);
		rule();
		int y = 48;
		const int lh = MenuDesignLineH();
		y = SurfWrapDesign(y, cHint, UiText(UiId::Text_8a9973fd, L"实战盯屏幕边缘看弹药成本高，把弹匣/备弹数字摆到准星旁"), MenuHintGap());
		for (int i = MenuRowBegin(kExtraAmmoHudMenuItems, g_menuSub); i < MenuRowEnd(kExtraAmmoHudMenuItems, g_menuSub); ++i) {
			const int digit = MenuRowDigit(i);
			MenuRowStyle rowColor = cText;
			switch (kExtraAmmoHudMenuItems[i].action) {
			case ExtraAmmoHudMenuAction::Toggle:
				swprintf_s(buf, 192, UiText(UiId::Text_cbbaeb33, L"[1] 显示额外弹药 HUD %s"), MenuOnOff(g_optAmmoHud));
				rowColor = MenuToggleStyle(g_optAmmoHud);
				break;
			case ExtraAmmoHudMenuAction::ToggleClipOnly:
				swprintf_s(buf, 192, UiText(UiId::Text_cf4ec8a1, L"[2] 只显示当前弹匣 %s"), MenuOnOff(g_optAmmoHudClipOnly));
				rowColor = MenuToggleStyle(g_optAmmoHudClipOnly);
				break;
			case ExtraAmmoHudMenuAction::ToggleSecClip:
				swprintf_s(buf, 192, UiText(UiId::Text_860392cc, L"[3] 显示副武器弹匣 %s"), MenuOnOff(g_optAmmoHudSecClip));
				rowColor = MenuToggleStyle(g_optAmmoHudSecClip);
				break;
			case ExtraAmmoHudMenuAction::AdjustScale:
				swprintf_s(buf, 192, UiText(UiId::Text_026b97c8, L"[4] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
					g_ammoHudScale, g_ammoHudFont);
				rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), cAdjust);
				break;
			case ExtraAmmoHudMenuAction::ResetPosition:
				wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_ea6053db, L"[5] 复位位置（准星右下方）"), _TRUNCATE);
				break;
			default:
				buf[0] = L'\0';
				rowColor = cMuted;
				break;
			}
			MenuRenumberItem(buf, _countof(buf), digit);
			line(y, rowColor, buf);
			y += lh + 4;
			switch (kExtraAmmoHudMenuItems[i].action) {
			case ExtraAmmoHudMenuAction::Toggle:
				y = SurfWrapDesign(y - 4, cHudOff, UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
				y = SurfWrapDesign(y, cMuted, UiText(UiId::Text_e55d709e, L"    仅显示手持枪械的弹药，原血条数字保留"), MenuHintGap());
				line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
				y += lh + 12;
				break;
			case ExtraAmmoHudMenuAction::ToggleClipOnly:
				y = SurfWrapDesign(y - 4, cMuted, UiText(UiId::Text_7dc4cd49, L"    开：准星旁只画弹匣；关：弹匣 + 后备弹药。原版弹药数字不受影响"), MenuHintGap());
				break;
			case ExtraAmmoHudMenuAction::ToggleSecClip:
				y = SurfWrapDesign(y - 4, cMuted, UiText(UiId::Text_49fb3a6e, L"    仅手持副枪时显示，可独立于主枪弹药开关使用"), MenuHintGap());
				break;
			default:
				break;
			}
		}
		footer();
	
}
