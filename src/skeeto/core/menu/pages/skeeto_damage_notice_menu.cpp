#include "menu/pages/skeeto_damage_notice_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "menu/shell/skeeto_menu_hud_scale.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_bounded_step.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/world.generated.h"
#include "skeeto_version.generated.h"

bool DamageSourceHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageDamageSourceHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kDamageSourceHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case DamageSourceHudMenuAction::Toggle:
		g_optDamageSourceHud = !g_optDamageSourceHud;
		if (!g_optDamageSourceHud) DamageSourceHudClear();
		break;
	case DamageSourceHudMenuAction::CycleMode:
	case DamageSourceHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case DamageSourceHudMenuAction::ResetPosition:
		DamageSourceHudResetPos();
		break;
	default:
		return true;
	}
	DamageSourceHudClamp();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool DamageSourceHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageDamageSourceHud) return false;
	const auto* selected = MenuRowAt(kDamageSourceHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == DamageSourceHudMenuAction::CycleMode) {
		g_damageSourceHudMode = g_damageSourceHudMode == 0 ? 1 : 0;
		DamageSourceHudClear();
		SaveSettings();
		return true;
	}
	if (MenuFontAdjustHeld()) {
		g_damageSourceHudFont = ClampAdd(g_damageSourceHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		DamageSourceHudClamp();
		SaveSettings();
	} else {
		MenuBumpHudScale(g_damageSourceHudScale, dir * kHudScaleStep);
		DamageSourceHudClamp();
	}
	return true;
}

void DamageSourceHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageDamageSourceHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, L"%s  v%s", UiText(UiId::DamageSourceHudTitle, L"伤害来源 HUD"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::DamageSourceHudPageHint,
		L"使用客户端收到的 player_hurt_concise；按伤害事件显示攻击者与扣血量。"), MenuHintGap());
	for (int i = MenuRowBegin(kDamageSourceHudMenuItems, g_menuSub); i < MenuRowEnd(kDamageSourceHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kDamageSourceHudMenuItems[i].action) {
		case DamageSourceHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::DamageSourceHudEnabled, L"[1] 显示伤害来源 HUD %s"), MenuOnOff(g_optDamageSourceHud));
			rowColor = MenuToggleStyle(g_optDamageSourceHud);
			break;
		case DamageSourceHudMenuAction::CycleMode:
			swprintf_s(buf, 192, UiText(UiId::DamageSourceHudMode, L"[2] 来源范围 【%s】"),
				UiText(g_damageSourceHudMode == 0 ? UiId::DamageSourceHudTeammates : UiId::DamageSourceHudAll,
					g_damageSourceHudMode == 0 ? L"仅队友" : L"全部来源"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case DamageSourceHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::DamageSourceHudSize, L"[3] 整体 【%d%%】  `-`/`=`；Shift 调字号 【%d】"),
				g_damageSourceHudScale, g_damageSourceHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case DamageSourceHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::DamageSourceHudReset, L"[4] 复位位置（右上）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 8;
		if (kDamageSourceHudMenuItems[i].action == DamageSourceHudMenuAction::ResetPosition) {
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::DamageSourceHudPositionHint,
				L"方向键全屏挪位置，Shift 大步移动。"));
			y += lh + 8;
		}
	}
	ui.Footer();
}

bool FriendlyFireHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageFriendlyFireHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kFriendlyFireHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case FriendlyFireHudMenuAction::Toggle:
		g_optFriendlyFireHud = !g_optFriendlyFireHud;
		if (!g_optFriendlyFireHud) FriendlyFireHudClear();
		break;
	case FriendlyFireHudMenuAction::Scope:
		return MenuSelectChoice(digit);
	case FriendlyFireHudMenuAction::ReverseCompat:
		g_optFriendlyFireReverseCompat = !g_optFriendlyFireReverseCompat;
		break;
	case FriendlyFireHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case FriendlyFireHudMenuAction::ResetPosition:
		FriendlyFireHudResetPos();
		break;
	default:
		return true;
	}
	FriendlyFireHudClamp();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool FriendlyFireHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageFriendlyFireHud) return false;
	const auto* selected = MenuRowAt(kFriendlyFireHudMenuItems, g_menuSub, MenuChoiceDigit());
	if (selected && selected->action == FriendlyFireHudMenuAction::Scope) {
		g_friendlyFireHudAll = !g_friendlyFireHudAll;
		FriendlyFireHudClear();
		SaveSettings();
		return true;
	}
	MenuBumpHudScale(g_friendlyFireHudScale, dir * kHudScaleStep);
	FriendlyFireHudClamp();
	return true;
}

void FriendlyFireHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageFriendlyFireHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, L"%s  v%s", UiText(UiId::FriendlyFireHudTitle, L"黑枪伤害提示 HUD"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint, UiText(UiId::FriendlyFireHudPageHint,
		L"全队模式也显示队友之间的误伤。自己受到的伤害只在伤害来源 HUD 中显示。反伤服兼容只识别最常见的「队友假 1 血 + 开枪者自伤」实现。"), MenuHintGap());
	for (int i = MenuRowBegin(kFriendlyFireHudMenuItems, g_menuSub); i < MenuRowEnd(kFriendlyFireHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kFriendlyFireHudMenuItems[i].action) {
		case FriendlyFireHudMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::FriendlyFireHudEnabled, L"[1] 黑枪伤害提示 HUD %s"), MenuOnOff(g_optFriendlyFireHud));
			rowColor = MenuToggleStyle(g_optFriendlyFireHud);
			break;
		case FriendlyFireHudMenuAction::Scope:
			swprintf_s(buf, 192, UiText(UiId::FriendlyFireHudScope, L"[2] 显示范围 【%s】"),
				g_friendlyFireHudAll ? UiText(UiId::FriendlyFireHudAll, L"全队") : UiText(UiId::FriendlyFireHudOwn, L"仅自己造成"));
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case FriendlyFireHudMenuAction::ReverseCompat:
			swprintf_s(buf, 192, UiText(UiId::FriendlyFireHudReverseCompat, L"[3] 反伤服兼容 %s"),
				MenuOnOff(g_optFriendlyFireReverseCompat));
			rowColor = MenuToggleStyle(g_optFriendlyFireReverseCompat);
			break;
		case FriendlyFireHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::FriendlyFireHudSize, L"[4] 整体 【%d%%】  `-`/`+`"), g_friendlyFireHudScale);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case FriendlyFireHudMenuAction::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::FriendlyFireHudReset, L"[5] 复位位置（右上）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 8;
		if (kFriendlyFireHudMenuItems[i].action == FriendlyFireHudMenuAction::ResetPosition) {
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::FriendlyFireHudPositionHint,
				L"方向键移动这个面板，按住 Shift 加速。"));
			y += lh + 8;
		}
	}
	ui.Footer();
}
