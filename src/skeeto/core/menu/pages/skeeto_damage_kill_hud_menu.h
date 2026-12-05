#pragma once
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/skeeto_ui_text.h"

enum class DamageKillHudAction { Toggle, Mode, Counter, Rings };
struct DamageKillHudMenuItem {
    UiId id;
    const wchar_t* text;
    DamageKillHudAction action;
};

inline constexpr DamageKillHudMenuItem kDamageKillHudMenuItems[] = {
    {UiId::ScriptDamageKillToggle, L"3D 伤害与击杀", DamageKillHudAction::Toggle},
    {UiId::ScriptDamageKillMode, L"飘字内容", DamageKillHudAction::Mode},
    {UiId::ScriptDamageKillCounter, L"战役击杀栏", DamageKillHudAction::Counter},
    {UiId::ScriptDamageKillRings, L"特感与 Boss 血量环", DamageKillHudAction::Rings},
};
static_assert(_countof(kDamageKillHudMenuItems) <= kMenuItemsPerPage);

bool DamageKillHudMenuKey(int digit);
bool DamageKillHudMenuAdjust(int dir);

template<class Line, class Rule, class Footer>
void DamageKillHudMenuPaint(Line line, Rule rule, Footer footer, COLORREF title, COLORREF hint, COLORREF adjust) {
    if (g_menuPage != kMenuPageDamageKillHud) return;
    line(10, title, UiText(UiId::ScriptDamageKillTitle, L"3D 伤害与击杀"));
    rule();
    int y = SurfWrapDesign(48, hint, UiText(UiId::ScriptDamageKillHint,
        L"需要预设素材包中的 3D 伤害与击杀素材。远程服务器上的伤害数字为估算。"), MenuHintGap());
    for (int i = 0; i < SinglePageMenuItemCount(kDamageKillHudMenuItems); ++i) {
        const auto& item = kDamageKillHudMenuItems[i];
        wchar_t row[192]{};
        if (item.action == DamageKillHudAction::Mode) {
            const wchar_t* modes[] = {
                UiText(UiId::ScriptDamageKillModeAll, L"伤害与连杀"),
                UiText(UiId::ScriptDamageKillModeKills, L"仅连杀"),
                UiText(UiId::ScriptDamageKillModeSkulls, L"仅骷髅"),
            };
            swprintf_s(row, L"[%d] %s %s", i + 1, UiText(item.id, item.text),
                modes[static_cast<int>(g_damageKillHud.mode)]);
            line(y, MenuChoiceLabel(row, _countof(row), i + 1, adjust), row);
        } else {
            const bool on = item.action == DamageKillHudAction::Toggle ? g_damageKillHud.enabled
                : item.action == DamageKillHudAction::Counter ? g_damageKillHud.counter : g_damageKillHud.rings;
            swprintf_s(row, L"[%d] %s %s", i + 1, UiText(item.id, item.text), MenuOnOff(on));
            line(y, MenuToggleRgb(on), row);
        }
        y += MenuDesignLineH();
    }
    footer();
}
