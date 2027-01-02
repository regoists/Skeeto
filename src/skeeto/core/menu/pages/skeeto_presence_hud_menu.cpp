#include "menu/pages/skeeto_presence_hud_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/world.generated.h"
#include "skeeto_version.generated.h"

bool BossPresenceHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageBossPresenceHud) return false;
	if (!digit) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kBossPresenceMenuItems, g_menuSub, digit);
	if (!item) return false;
	if (item->action == BossPresenceEdit::Scale) return MenuSelectChoice(digit);
	BossPresenceHudApplyEdit(item->action, 0);
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool BossPresenceHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageBossPresenceHud) return false;
	BossPresenceHudApplyEdit(MenuFontAdjustHeld() ? BossPresenceEdit::Font : BossPresenceEdit::Scale, dir);
	SaveSettings();
	return true;
}

void BossPresenceHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageBossPresenceHud) return;
	const auto& boss = g_bossPresence;
	wchar_t buf[192]{};
	ui.Line(10, ui.cTitle, UiText(UiId::BossPresenceName, L"Tank / Witch 数量 HUD"));
	ui.Rule();
	int y = SurfWrapDesign(48, ui.cHint, UiText(UiId::BossPresenceHint, L"灰色表示零只，单只亮色，多只加深警示。Witch 只统计客户端已同步的存活个体，远处可能漏计。"), MenuHintGap());
	const int step = MenuDesignLineH() + 10;
	for (int i = MenuRowBegin(kBossPresenceMenuItems, g_menuSub); i < MenuRowEnd(kBossPresenceMenuItems, g_menuSub); ++i) {
		const auto& item = kBossPresenceMenuItems[i];
		const int digit = MenuRowDigit(i);
		const auto text = UiText(item.id, item.text);
		MenuRowStyle color = ui.cAdjust;
		if (item.action == BossPresenceEdit::Scale)
			swprintf_s(buf, text, boss.scale, boss.font);
		else if (item.action == BossPresenceEdit::Reset)
			wcsncpy_s(buf, text, _TRUNCATE);
		else {
			const bool enabled = item.action == BossPresenceEdit::Tank ? boss.tank : boss.witch;
			swprintf_s(buf, text, MenuOnOff(enabled));
			color = MenuToggleStyle(enabled);
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		if (item.action == BossPresenceEdit::Scale)
			color = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
		ui.Line(y, color, buf);
		y += step;
		if (item.action == BossPresenceEdit::Scale) {
			ui.Line(y, ui.cHint, UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += step;
		}
	}
	ui.Footer();
}

bool SiPresenceHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageSiPresenceHud) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kSiPresenceHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	if (item->action == SiPresenceHudEdit::AdjustScale) return MenuSelectChoice(digit);
	SiPresenceHudApplyEdit(item->action, 0);
	SaveSettings();
	Log("menu: siPresence total=%d smoker=%d common=%d ox=%d oy=%d font=%d scale=%d",
		g_siPresenceHud.total ? 1 : 0, g_siPresenceHud.smoker ? 1 : 0, g_siPresenceHud.common ? 1 : 0,
		g_siPresenceHud.x, g_siPresenceHud.y,
		g_siPresenceHud.font, g_siPresenceHud.scale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool SiPresenceHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageSiPresenceHud) return false;
	SiPresenceHudApplyEdit(MenuFontAdjustHeld() ? SiPresenceHudEdit::AdjustFont : SiPresenceHudEdit::AdjustScale, dir);
	SaveSettings();
	return true;
}

void SiPresenceHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSiPresenceHud) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_0dfdd98a, L"在场特感与普感数量 HUD  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kSiPresenceHudMenuItems, g_menuSub); i < MenuRowEnd(kSiPresenceHudMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kSiPresenceHudMenuItems[i].action) {
		case SiPresenceHudEdit::ToggleTotal:
			swprintf_s(buf, 192, UiText(UiId::Text_3fc5a8a7, L"[1] 显示普通特感总数 %s"), MenuOnOff(g_siPresenceHud.total));
			rowColor = MenuToggleStyle(g_siPresenceHud.total);
			break;
		case SiPresenceHudEdit::ToggleSmoker:
			swprintf_s(buf, 192, UiText(UiId::Text_3ad1c6c1, L"[2] 显示在场 Smoker 数量 %s"), MenuOnOff(g_siPresenceHud.smoker));
			rowColor = MenuToggleStyle(g_siPresenceHud.smoker);
			break;
		case SiPresenceHudEdit::ToggleCommon:
			swprintf_s(buf, 192, UiText(UiId::SiPresenceToggleCommon, L"[3] 显示普感数量 %s"), MenuOnOff(g_siPresenceHud.common));
			rowColor = MenuToggleStyle(g_siPresenceHud.common);
			break;
		case SiPresenceHudEdit::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_97b80292, L"[3] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+`-`/`=`"),
				g_siPresenceHud.scale, g_siPresenceHud.font);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case SiPresenceHudEdit::ResetPosition:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_96a4811a, L"[4] 复位位置（上中）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 8;
		if (kSiPresenceHudMenuItems[i].action == SiPresenceHudEdit::ToggleTotal) {
			y = SurfWrapDesign(y - 4, ui.cHint, UiText(UiId::Text_5bcb188a, L"    只统计六种存活的普通特感，不含 Tank 和灵魂状态的特感。"), MenuHintGap());
		} else if (kSiPresenceHudMenuItems[i].action == SiPresenceHudEdit::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		} else if (kSiPresenceHudMenuItems[i].action == SiPresenceHudEdit::ToggleCommon) {
			y = SurfWrapDesign(y - 4, ui.cHint, UiText(UiId::Text_2d77327e, L"    本地服统计全图存活普感；专服只统计客户端同步到的普感。"), MenuHintGap());
		}
	}
	ui.Footer();
}
