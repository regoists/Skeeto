#include "menu/pages/skeeto_ammo_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "hud/ammo/skeeto_ammo_hud.h"
#include "shared/skeeto_runtime.h"

static bool AmmoGfxHudMenuKeyImpl(int digit, int dir) {
	if (g_menuPage != kMenuPageAmmoGfxHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const AmmoGfxHudMenuItem* item = MenuRowAt(kAmmoGfxHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	auto gauge = g_ammoGauge;
	switch (item->action) {
	case AmmoGfxHudMenuAction::CycleStyle:
		if (!dir) return MenuSelectChoice(digit);
		gauge.style = MenuCycleValue({0, 1, 3}, gauge.style, dir);
		break;
	case AmmoGfxHudMenuAction::AdjustScale:
		if (!dir) return MenuSelectChoice(digit);
		gauge.scale = ClampAdd(gauge.scale, dir * 10, 50, 200);
		break;
	case AmmoGfxHudMenuAction::PosOrReset:
		if (gauge.style == 1) {
			AmmoSegHudResetPos();
		} else if (gauge.style == 3) {
			if (!dir) return MenuSelectChoice(digit);
			gauge.position = MenuCycleWrap(gauge.position, 0, 3, dir);
		} else return false;
		break;
	default:
		return false;
	}
	ApplyAmmoGauge(gauge);
	SaveSettings();
	Log("menu: ammoGfx style=%d pos=%d scale=%d ox=%d oy=%d",
		g_ammoGauge.style, g_ammoGauge.position, g_ammoGauge.scale, g_ammoSegOffX, g_ammoSegOffY);
	EngClientCmd("play buttons/button14");
	return true;
}

static bool UpgradeAmmoHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageUpgradeAmmoHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const UpgradeAmmoHudMenuItem* item = MenuRowAt(kUpgradeAmmoHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case UpgradeAmmoHudMenuAction::Toggle: {
		bool& enabled = g_upgradeAmmoHud.*item->option;
		enabled = !enabled;
		break;
	}
	case UpgradeAmmoHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case UpgradeAmmoHudMenuAction::ResetPosition:
		UpgradeAmmoHudResetPos();
		break;
	default:
		return false;
		break;
	}
	ClampUpgradeAmmoHud();
	SaveSettings();
	Log("menu: upgradeAmmoHud=%d explosive=%d incendiary=%d laser=%d ox=%d oy=%d scale=%d",
		g_upgradeAmmoHud.enabled, g_upgradeAmmoHud.explosive, g_upgradeAmmoHud.incendiary,
		g_upgradeAmmoHud.laser, g_upgradeAmmoHudOffX, g_upgradeAmmoHudOffY, g_upgradeAmmoHudScale);
	EngClientCmd("play buttons/button14");
	return true;
}

static bool ExtraAmmoHudMenuKeyImpl(int digit) {
	if (g_menuPage != kMenuPageExtraAmmoHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ExtraAmmoHudMenuItem* item = MenuRowAt(kExtraAmmoHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ExtraAmmoHudMenuAction::Toggle:
		g_optAmmoHud = !g_optAmmoHud;
		break;
	case ExtraAmmoHudMenuAction::ToggleClipOnly:
		g_optAmmoHudClipOnly = !g_optAmmoHudClipOnly;
		break;
	case ExtraAmmoHudMenuAction::ToggleSecClip:
		g_optAmmoHudSecClip = !g_optAmmoHudSecClip;
		break;
	case ExtraAmmoHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case ExtraAmmoHudMenuAction::ResetPosition:
		AmmoHudResetPos();
		break;
	default:
		return true;
	}
	ClampAmmoHud();
	SaveSettings();
	Log("menu: ammohud=%d clip_only=%d sec_clip=%d ox=%d oy=%d font=%d",
		g_optAmmoHud ? 1 : 0, g_optAmmoHudClipOnly ? 1 : 0, g_optAmmoHudSecClip ? 1 : 0,
		g_ammoHudOffX, g_ammoHudOffY, g_ammoHudFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool AmmoHudMenuKey(int digit) {
	if (ExtraAmmoHudMenuKeyImpl(digit)) return true;
	if (AmmoGfxHudMenuKeyImpl(digit, 0)) return true;
	return UpgradeAmmoHudMenuKeyImpl(digit);
}

static bool ExtraAmmoHudMenuAdjustImpl(int dir) {
	if (g_menuPage != kMenuPageExtraAmmoHud) return false;

	if (MenuFontAdjustHeld()) {
		AmmoHudAdjustFont(dir);
		SaveSettings();
	} else {
		MenuBumpHudScale(g_ammoHudScale, dir * kHudScaleStep);
	}
	return true;
}

bool AmmoHudMenuAdjust(int dir) {
	if (ExtraAmmoHudMenuAdjustImpl(dir)) return true;
	if (g_menuPage == kMenuPageAmmoGfxHud) {
		if (const int digit = MenuChoiceDigit()) AmmoGfxHudMenuKeyImpl(digit, dir);
		return true;
	}
	if (g_menuPage == kMenuPageUpgradeAmmoHud) {
		g_upgradeAmmoHudScale = ClampAdd(g_upgradeAmmoHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_upgradeAmmoHudScale = HudClampScale(g_upgradeAmmoHudScale);
		SaveSettings();
		return true;
	}
	return false;
}

void UpgradeAmmoHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageUpgradeAmmoHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_4cf125a1, L"高爆弹 / 燃烧弹 / 激光 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_c4a7ca12,
	        L"总开关控制整组显示，关闭后保留下方各项选择。特殊弹药图标旁显示剩余发数，打完后图标消失。"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kUpgradeAmmoHudMenuItems, g_menuSub);
	    i < MenuRowEnd(kUpgradeAmmoHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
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
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case UpgradeAmmoHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), label, _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cHint;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		if (row.action == UpgradeAmmoHudMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh;
		}
	}
	ui.Footer();
}

void ExtraAmmoHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageExtraAmmoHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_f6a1e46d, L"额外的主武器子弹数HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::Text_8a9973fd, L"实战盯屏幕边缘看弹药成本高，把弹匣/备弹数字摆到准星旁"), MenuHintGap());
	for (int i = MenuRowBegin(kExtraAmmoHudMenuItems, g_menuSub); i < MenuRowEnd(kExtraAmmoHudMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kExtraAmmoHudMenuItems[i].action) {
		case ExtraAmmoHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_cbbaeb33, L"[1] 显示额外弹药 HUD %s"), MenuOnOff(g_optAmmoHud));
			rowColor = MenuToggleStyle(g_optAmmoHud);
			break;
		case ExtraAmmoHudMenuAction::ToggleClipOnly:
			swprintf_s(buf, 192, UiText(UiId::Text_cf4ec8a1, L"[2] 只显示当前弹匣 %s"),
			    MenuOnOff(g_optAmmoHudClipOnly));
			rowColor = MenuToggleStyle(g_optAmmoHudClipOnly);
			break;
		case ExtraAmmoHudMenuAction::ToggleSecClip:
			swprintf_s(buf, 192, UiText(UiId::Text_860392cc, L"[3] 显示副武器弹匣 %s"),
			    MenuOnOff(g_optAmmoHudSecClip));
			rowColor = MenuToggleStyle(g_optAmmoHudSecClip);
			break;
		case ExtraAmmoHudMenuAction::AdjustScale:
			swprintf_s(buf, 192,
			    UiText(UiId::Text_026b97c8, L"[4] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift/Ctrl+`-`/`=`"),
			    g_ammoHudScale, g_ammoHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case ExtraAmmoHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_ea6053db, L"[5] 复位位置（准星右下方）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		switch (kExtraAmmoHudMenuItems[i].action) {
		case ExtraAmmoHudMenuAction::Toggle:
			y = SurfWrapDesign(y - 4, ui.cHudOff,
			    UiText(UiId::Text_200846ae, L"    关掉后须关闭菜单，该项才会从画面消失"), MenuHintGap());
			y = SurfWrapDesign(y, ui.cMuted,
			    UiText(UiId::Text_e55d709e, L"    仅显示手持枪械的弹药，原血条数字保留"), MenuHintGap());
			ui.Line(y, RGB(180, 220, 255),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
			break;
		case ExtraAmmoHudMenuAction::ToggleClipOnly:
			y = SurfWrapDesign(y - 4, ui.cMuted,
			    UiText(UiId::Text_7dc4cd49, L"    开：准星旁只画弹匣；关：弹匣 + 后备弹药。原版弹药数字不受影响"),
			    MenuHintGap());
			break;
		case ExtraAmmoHudMenuAction::ToggleSecClip:
			y = SurfWrapDesign(y - 4, ui.cMuted,
			    UiText(UiId::Text_49fb3a6e, L"    仅手持副枪时显示，可独立于主枪弹药开关使用"), MenuHintGap());
			break;
		default:
			break;
		}
	}
	ui.Footer();
}

void AmmoGfxHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageAmmoGfxHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, L"%s  v%s", UiText(UiId::AmmoGfxHudName, L"图形化弹药显示 HUD"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::AmmoGfxHudHint, L"分段格 / 直线条；与额外弹药数字 HUD 互不影响"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kAmmoGfxHudMenuItems, g_menuSub); i < MenuRowEnd(kAmmoGfxHudMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kAmmoGfxHudMenuItems[i].action) {
		case AmmoGfxHudMenuAction::CycleStyle: {
			const wchar_t* styleName = UiText(UiId::AmmoGfxModeOff, L"关");
			if (g_ammoGauge.style == 1)
				styleName = UiText(UiId::AmmoGfxModeSeg, L"分段格");
			else if (g_ammoGauge.style == 3)
				styleName = UiText(UiId::AmmoGfxModeBar, L"直线条");
			swprintf_s(buf, 192, UiText(UiId::AmmoGfxModeRow, L"[1] 样式 [%s]"), styleName);
			rowColor = MenuToggleStyle(g_ammoGauge.style != 0);
			break;
		}
		case AmmoGfxHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::AmmoGfxScaleRow, L"[2] 大小 [%d%%]"), g_ammoGauge.scale);
			rowColor = ui.cAdjust;
			break;
		case AmmoGfxHudMenuAction::PosOrReset:
			if (g_ammoGauge.style == 1) {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::AmmoGfxSegResetPos, L"[3] 复位位置"), _TRUNCATE);
			} else if (g_ammoGauge.style == 3) {
				const wchar_t* posName = UiText(UiId::AmmoGfxPosRight, L"右");
				if (g_ammoGauge.position == 0)
					posName = UiText(UiId::AmmoGfxPosUp, L"上");
				else if (g_ammoGauge.position == 1)
					posName = UiText(UiId::AmmoGfxPosDown, L"下");
				else if (g_ammoGauge.position == 2)
					posName = UiText(UiId::AmmoGfxPosLeft, L"左");
				swprintf_s(buf, 192, UiText(UiId::AmmoGfxPosRow, L"[3] 方位 [%s]"), posName);
			} else {
				wcsncpy_s(buf, _countof(buf), UiText(UiId::AmmoGfxNeedStyle, L"[3] 先选择分段格或直线条"),
				    _TRUNCATE);
				rowColor = ui.cMuted;
			}
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		const auto action = kAmmoGfxHudMenuItems[i].action;
		if (action == AmmoGfxHudMenuAction::CycleStyle || action == AmmoGfxHudMenuAction::AdjustScale ||
		    (action == AmmoGfxHudMenuAction::PosOrReset && g_ammoGauge.style == 3))
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		switch (kAmmoGfxHudMenuItems[i].action) {
		case AmmoGfxHudMenuAction::CycleStyle:
			y = SurfWrapDesign(y - 4, ui.cMuted,
			    UiText(UiId::AmmoGfxModeHint, L"    直线条：实心槽+填充+光标；分段格：白/黄/红阶跃"),
			    MenuHintGap());
			break;
		case AmmoGfxHudMenuAction::PosOrReset:
			if (g_ammoGauge.style == 1) {
				ui.Line(y, RGB(180, 220, 255),
				    UiText(UiId::AmmoGfxSegMoveHint, L"    方向键自由挪位置（按住 Shift 大步）"));
				y += lh + 12;
			} else if (g_ammoGauge.style == 3) {
				y = SurfWrapDesign(y - 4, ui.cMuted,
				    UiText(UiId::AmmoGfxPosHint, L"    默认准星右侧；右侧从上到下减少"), MenuHintGap());
			} else {
				y = SurfWrapDesign(y - 4, ui.cMuted,
				    UiText(UiId::AmmoGfxNeedStyle, L"    先选择分段格或直线条；关闭时不绘制"), MenuHintGap());
			}
			break;
		default:
			break;
		}
	}
	ui.Footer();
}
