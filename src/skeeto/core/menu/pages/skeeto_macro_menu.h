#pragma once
#include "macro/skeeto_macro.h"
#include "menu/pages/skeeto_local_listen_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "shared/ui_ids/macro.generated.h"
#include "skeeto_version.generated.h"

enum class MacroMenuAction { Toggle, Edit, Stop };
struct MacroMenuItem { UiToken id; const wchar_t* text; MacroMenuAction action; };
inline constexpr MacroMenuItem kMacroMenuItems[] = {
    {UiId::MacroMaster, L"[1] 启用智能按键宏 %s", MacroMenuAction::Toggle},
    {UiId::MacroEditor, L"[2] 打开宏编辑器", MacroMenuAction::Edit},
    {UiId::MacroStop, L"[3] 停止所有宏", MacroMenuAction::Stop},
};

inline void MacroMenuKey(int digit) {
    if (!digit) { MenuNavigate(kMenuPageLocalListen, LocalListenSubForTarget(kMenuPageMacros)); return; }
    const auto* item = MenuRowAt(kMacroMenuItems, g_menuSub, digit);
    if (!item || !skmacro::Available()) return;
    switch (item->action) {
    case MacroMenuAction::Toggle: skmacro::SetEnabled(!skmacro::Enabled()); break;
    case MacroMenuAction::Edit: skmacro::OpenEditor(); break;
    case MacroMenuAction::Stop: skmacro::Stop(); break;
    }
}

template<class Line, class Rule, class Footer>
void MacroMenuPaint(Line line, Rule rule, Footer footer, COLORREF title, COLORREF text, COLORREF hint, COLORREF muted) {
    const bool unlocked = skmacro::Available();
    wchar_t label[192]{};
    swprintf_s(label, UiText(UiId::MacroPage, L"智能按键宏  v%s"), SKEETO_VERSION_W);
    line(10, title, label);
    rule();
    int y = 60;
    for (int i = MenuRowBegin(kMacroMenuItems, g_menuSub); i < MenuRowEnd(kMacroMenuItems, g_menuSub); ++i) {
        const auto& item = kMacroMenuItems[i];
        const bool toggle = item.action == MacroMenuAction::Toggle;
        if (toggle) swprintf_s(label, UiText(item.id, item.text), MenuOnOff(skmacro::Enabled()));
        else wcscpy_s(label, UiText(item.id, item.text));
        MenuRenumberItem(label, _countof(label), MenuRowDigit(i));
        MenuRowStyle style = unlocked ? text : muted;
        if (toggle && unlocked) style = MenuToggleStyle(skmacro::Enabled());
        line(y, style, label);
        y += MenuDesignLineH();
        if (toggle) y = SurfWrapDesign(y, hint, UiText(UiId::AssistLocal, L"    仅本地服主机可用"), MenuHintGap());
        if (item.action == MacroMenuAction::Edit)
            y = SurfWrapDesign(y, hint, UiText(UiId::MacroEditHint, L"    选择预设或录制键鼠操作，设置组合键、时间轴和触发条件。"), MenuHintGap());
    }
    footer();
}
