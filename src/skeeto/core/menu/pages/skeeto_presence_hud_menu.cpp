#include "menu/pages/skeeto_presence_hud_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "settings/skeeto_memory_si_settings.h"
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

static void ResetUnusedPresenceSamples() {
	if (!g_optSiPresenceTotal && !g_optSiPresenceSmoker && !g_optSiPresenceCommon
		&& !g_bossPresence.tank && !g_bossPresence.witch)
		SiPresenceHudRequestReset();
}

bool BossPresenceHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageBossPresenceHud) return false;
	auto& boss = g_bossPresence;
	if (!digit) {
		MenuNavigate(kMenuPageCustomHudHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kBossPresenceMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case BossPresenceAction::Tank: boss.tank = !boss.tank; break;
	case BossPresenceAction::Witch: boss.witch = !boss.witch; break;
	case BossPresenceAction::Scale:
		return MenuSelectChoice(digit);
	case BossPresenceAction::Reset:
		boss.absolute = false;
		boss.x = 0;
		boss.y = BossPresenceSettings{}.y;
		break;
	default: return false;
	}
	ResetUnusedPresenceSamples();
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
}

bool BossPresenceHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageBossPresenceHud) return false;
	auto& boss = g_bossPresence;
	if (MenuFontAdjustHeld()) {
		boss.font = ClampAdd(boss.font, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		SaveSettings();
	} else MenuBumpHudScale(boss.scale, dir * kHudScaleStep);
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
		if (item.action == BossPresenceAction::Scale)
			swprintf_s(buf, text, boss.scale, boss.font);
		else if (item.action == BossPresenceAction::Reset)
			wcsncpy_s(buf, text, _TRUNCATE);
		else {
			const bool enabled = item.action == BossPresenceAction::Tank ? boss.tank : boss.witch;
			swprintf_s(buf, text, MenuOnOff(enabled));
			color = MenuToggleStyle(enabled);
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		if (item.action == BossPresenceAction::Scale)
			color = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
		ui.Line(y, color, buf);
		y += step;
		if (item.action == BossPresenceAction::Scale) {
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
	switch (item->action) {
	case SiPresenceHudMenuAction::ToggleTotal:
		g_optSiPresenceTotal = !g_optSiPresenceTotal;
		break;
	case SiPresenceHudMenuAction::ToggleSmoker:
		g_optSiPresenceSmoker = !g_optSiPresenceSmoker;
		break;
	case SiPresenceHudMenuAction::ToggleCommon:
		g_optSiPresenceCommon = !g_optSiPresenceCommon;
		break;
	case SiPresenceHudMenuAction::AdjustScale:
		return MenuSelectChoice(digit);
	case SiPresenceHudMenuAction::ResetPosition:
		g_siPresenceHudAlign = 4;
		g_siPresenceHudAbs = false;
		g_siPresenceHudOffX = 0;
		g_siPresenceHudOffY = 86;
		break;
	default:
		return true;
	}
	ResetUnusedPresenceSamples();
	ClampSiPresenceHud();
	SaveSettings();
	Log("menu: siPresence total=%d smoker=%d common=%d ox=%d oy=%d font=%d scale=%d",
		g_optSiPresenceTotal ? 1 : 0, g_optSiPresenceSmoker ? 1 : 0, g_optSiPresenceCommon ? 1 : 0,
		g_siPresenceHudOffX, g_siPresenceHudOffY,
		g_siPresenceHudFont, g_siPresenceHudScale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool SiPresenceHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageSiPresenceHud) return false;
	if (MenuFontAdjustHeld()) {
		g_siPresenceHudFont = ClampAdd(g_siPresenceHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		g_siPresenceHudLayoutFont = g_siPresenceHudFont;
		SaveSettings();
	} else MenuBumpHudScale(g_siPresenceHudScale, dir * kHudScaleStep);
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
		case SiPresenceHudMenuAction::ToggleTotal:
			swprintf_s(buf, 192, UiText(UiId::Text_3fc5a8a7, L"[1] 显示普通特感总数 %s"), MenuOnOff(g_optSiPresenceTotal));
			rowColor = MenuToggleStyle(g_optSiPresenceTotal);
			break;
		case SiPresenceHudMenuAction::ToggleSmoker:
			swprintf_s(buf, 192, UiText(UiId::Text_3ad1c6c1, L"[2] 显示在场 Smoker 数量 %s"), MenuOnOff(g_optSiPresenceSmoker));
			rowColor = MenuToggleStyle(g_optSiPresenceSmoker);
			break;
		case SiPresenceHudMenuAction::ToggleCommon:
			swprintf_s(buf, 192, UiText(UiId::SiPresenceToggleCommon, L"[3] 显示普感数量 %s"), MenuOnOff(g_optSiPresenceCommon));
			rowColor = MenuToggleStyle(g_optSiPresenceCommon);
			break;
		case SiPresenceHudMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::Text_97b80292, L"[3] 整体 【%d%%】  `-`/`=`  字号 【%d】  Shift+`-`/`=`"),
				g_siPresenceHudScale, g_siPresenceHudFont);
			rowColor = MenuShortcutLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case SiPresenceHudMenuAction::ResetPosition:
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
		if (kSiPresenceHudMenuItems[i].action == SiPresenceHudMenuAction::ToggleTotal) {
			y = SurfWrapDesign(y - 4, ui.cHint, UiText(UiId::Text_5bcb188a, L"    只统计六种存活的普通特感，不含 Tank 和灵魂状态的特感。"), MenuHintGap());
		} else if (kSiPresenceHudMenuItems[i].action == SiPresenceHudMenuAction::AdjustScale) {
			ui.Line(y, RGB(180, 220, 255), UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"));
			y += lh + 12;
		} else if (kSiPresenceHudMenuItems[i].action == SiPresenceHudMenuAction::ToggleCommon) {
			y = SurfWrapDesign(y - 4, ui.cHint, UiText(UiId::Text_2d77327e, L"    本地服统计全图存活普感；专服只统计客户端同步到的普感。"), MenuHintGap());
		}
	}
	ui.Footer();
}
