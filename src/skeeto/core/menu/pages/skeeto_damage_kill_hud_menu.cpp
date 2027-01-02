#include "menu/pages/skeeto_damage_kill_hud_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"

#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"

bool DamageKillHudMenuKey(int digit) {
    if (g_menuPage != kMenuPageDamageKillHud) return false;
    if (digit == 0) {
        MenuNavigate(kMenuPageHitFeedback);
        EngClientCmd("play buttons/button11");
        return true;
    }
    const auto* item = MenuRowAt(kDamageKillHudMenuItems, g_menuSub, digit);
    if (!item) return false;
    switch (item->action) {
    case DamageKillHudAction::Toggle:
        g_damageKillHud.enabled = !g_damageKillHud.enabled;
        DamageKillHudReset();
        WitchHpReleaseIfUnused();
        break;
    case DamageKillHudAction::Mode:
    case DamageKillHudAction::CounterMode:
        return MenuSelectChoice(digit);
    case DamageKillHudAction::DamageStyle:
        return MenuSelectChoice(digit);
    case DamageKillHudAction::SpecialOnly:
        g_damageKillHud.specialOnly = !g_damageKillHud.specialOnly;
        break;
    case DamageKillHudAction::Counter:
        g_damageKillHud.counter = !g_damageKillHud.counter;
        break;
    case DamageKillHudAction::ResetPosition:
        DamageKillHudResetCounterPosition();
        break;
    case DamageKillHudAction::Rings:
        g_damageKillHud.rings = !g_damageKillHud.rings;
        WitchHpReleaseIfUnused();
        break;
    }
    DamageKillHudSyncCounterSettings();
    SaveSettings();
    EngClientCmd("play buttons/button14");
    return true;
}

bool DamageKillHudMenuAdjust(int dir) {
    if (g_menuPage != kMenuPageDamageKillHud) return false;
    const auto* item = MenuRowAt(kDamageKillHudMenuItems, g_menuSub, MenuChoiceDigit());
    if (!item) return true;
    if (item->action == DamageKillHudAction::DamageStyle) {
        g_damageKillHud.cumulative = !g_damageKillHud.cumulative;
    } else if (item->action == DamageKillHudAction::Mode) {
        g_damageKillHud.mode = static_cast<DamageKillPopupMode>(MenuCycleWrap(static_cast<int>(g_damageKillHud.mode),
            0, static_cast<int>(DamageKillPopupMode::Count) - 1, dir));
        DamageKillHudReset();
    } else if (item->action == DamageKillHudAction::CounterMode) {
        g_damageKillHud.counterMode = static_cast<DamageKillCounterMode>(MenuCycleWrap(
            static_cast<int>(g_damageKillHud.counterMode), 0,
            static_cast<int>(DamageKillCounterMode::Count) - 1, dir));
        DamageKillHudSyncCounterSettings();
    } else {
        return true;
    }
    SaveSettings();
    EngClientCmd("play buttons/button14");
    return true;
}

void DamageKillHudMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageDamageKillHud) return;
	ui.Line(10, ui.cTitle, UiText(UiId::ScriptDamageKillTitle, L"3D 伤害与击杀"));
	ui.Rule();
	int y = SurfWrapDesign(48, RGB(255, 222, 80),
	    UiText(UiId::ScriptDamageKillHint, L"需要预设素材包中的 3D 伤害与击杀素材。远程服务器上的伤害数字为估算。"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kDamageKillHudMenuItems, g_menuSub);
	    i < MenuRowEnd(kDamageKillHudMenuItems, g_menuSub); ++i) {
		const auto& item = kDamageKillHudMenuItems[i];
		wchar_t row[192]{};
		if (item.action == DamageKillHudAction::Mode) {
			const wchar_t* modes[] = {
			    UiText(UiId::ScriptDamageKillModeAll, L"伤害与连杀"),
			    UiText(UiId::ScriptDamageKillModeKills, L"仅连杀"),
			    UiText(UiId::ScriptDamageKillModeSkulls, L"仅骷髅"),
			    UiText(UiId::ScriptDamageKillDamageOnly, L"仅显示伤害"),
			};
			static_assert(_countof(modes) == static_cast<int>(DamageKillPopupMode::Count));
			swprintf_s(row, L"[%d] %s %s", MenuRowDigit(i), UiText(item.id, item.text),
			    modes[static_cast<int>(g_damageKillHud.mode)]);
			MenuRenumberItem(row, _countof(row), MenuRowDigit(i));
			ui.Line(y, MenuChoiceLabel(row, _countof(row), MenuRowDigit(i), ui.cAdjust), row);
		} else if (item.action == DamageKillHudAction::DamageStyle) {
			const wchar_t* style = g_damageKillHud.cumulative
			                           ? UiText(UiId::ScriptDamageKillCumulative, L"累计显示")
			                           : UiText(UiId::ScriptDamageKillSeparate, L"单独显示");
			swprintf_s(row, L"[%d] %s %s", MenuRowDigit(i), UiText(item.id, item.text), style);
			MenuRenumberItem(row, _countof(row), MenuRowDigit(i));
			ui.Line(y, MenuChoiceLabel(row, _countof(row), MenuRowDigit(i), ui.cAdjust), row);
			if (g_damageKillHud.cumulative) {
				y = SurfWrapDesign(y + MenuDesignLineH(), RGB(255, 222, 80),
				    UiText(UiId::ScriptDamageKillCumulativeHint,
				        L"    同一目标每次命中后 1 秒内再命中，伤害继续累计。不同目标分开计算。"),
				    MenuHintGap());
				continue;
			}
		} else if (item.action == DamageKillHudAction::CounterMode) {
			const wchar_t* modes[] = {
			    UiText(UiId::ScriptDamageKillCampaign, L"战役累计"),
			    UiText(UiId::Text_18dd6f3d, L"章节重置、团灭不清零"),
			    UiText(UiId::Text_d9ac0ea8, L"章节重置、团灭清零"),
			    UiText(UiId::Text_1e490c45, L"章节不重置"),
			    UiText(UiId::Text_84853399, L"持久化存储"),
			};
			static_assert(_countof(modes) == static_cast<int>(DamageKillCounterMode::Count));
			swprintf_s(row, L"[%d] %s %s", MenuRowDigit(i), UiText(item.id, item.text),
			    modes[static_cast<int>(g_damageKillHud.counterMode)]);
			MenuRenumberItem(row, _countof(row), MenuRowDigit(i));
			ui.Line(y, MenuChoiceLabel(row, _countof(row), MenuRowDigit(i), ui.cAdjust), row);
		} else if (item.action == DamageKillHudAction::ResetPosition) {
			swprintf_s(row, L"[%d] %s", MenuRowDigit(i), UiText(item.id, item.text));
			ui.Line(y, ui.cText, row);
			y = SurfWrapDesign(y + MenuDesignLineH(), RGB(255, 222, 80),
			    UiText(UiId::Text_5e126387, L"    方向键全屏挪位置（按住连移，Shift 大步）"), MenuHintGap());
			continue;
		} else {
			const bool on = item.action == DamageKillHudAction::Toggle        ? g_damageKillHud.enabled
			                : item.action == DamageKillHudAction::SpecialOnly ? g_damageKillHud.specialOnly
			                : item.action == DamageKillHudAction::Counter     ? g_damageKillHud.counter
			                                                                  : g_damageKillHud.rings;
			swprintf_s(row, L"[%d] %s %s", MenuRowDigit(i), UiText(item.id, item.text), MenuOnOff(on));
			MenuRenumberItem(row, _countof(row), MenuRowDigit(i));
			ui.Line(y, MenuToggleStyle(on), row);
		}
		y += MenuDesignLineH();
	}
	ui.Footer();
}
