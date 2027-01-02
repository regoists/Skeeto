#include "menu/pages/skeeto_macro_menu.h"
#include "macro/skeeto_macro.h"
#include "menu/pages/skeeto_local_listen_menu.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/macro.generated.h"
#include "skeeto_version.generated.h"

namespace {
enum class MacroMenuAction { Toggle, Edit, Stop };
struct MacroMenuItem { UiToken id; const wchar_t* text; MacroMenuAction action; };
constexpr MacroMenuItem kMacroMenuItems[] = {
    {UiId::MacroMaster, L"[1] 启用智能按键宏 %s", MacroMenuAction::Toggle},
    {UiId::MacroEditor, L"[2] 打开宏编辑器", MacroMenuAction::Edit},
    {UiId::MacroStop, L"[3] 停止所有宏", MacroMenuAction::Stop},
};
} // namespace

int MacroMenuPageCount() {
    return MenuRowPages(kMacroMenuItems);
}

void MacroMenuKey(int digit) {
    if (!digit) {
        MenuNavigate(kMenuPageLocalListen, LocalListenSubForTarget(kMenuPageMacros));
        return;
    }
    const auto* item = MenuRowAt(kMacroMenuItems, g_menuSub, digit);
    if (!item || !skmacro::Available()) return;
    switch (item->action) {
    case MacroMenuAction::Toggle: skmacro::SetEnabled(!skmacro::Enabled()); break;
    case MacroMenuAction::Edit: skmacro::OpenEditor(); break;
    case MacroMenuAction::Stop: skmacro::Stop(); break;
    }
}

void MacroMenuPaint(MenuPagePaint& ui) {
    const bool unlocked = skmacro::Available();
    wchar_t label[192]{};
    swprintf_s(label, UiText(UiId::MacroPage, L"智能按键宏  v%s"), SKEETO_VERSION_W);
    ui.Line(10, ui.cTitle, label);
    ui.Rule();
    int y = 60;
    for (int i = MenuRowBegin(kMacroMenuItems, g_menuSub); i < MenuRowEnd(kMacroMenuItems, g_menuSub); ++i) {
        const auto& item = kMacroMenuItems[i];
        const bool toggle = item.action == MacroMenuAction::Toggle;
        MenuRowStyle style = unlocked ? ui.cText : ui.cMuted;
        if (toggle) {
            const bool enabled = skmacro::Enabled();
            swprintf_s(label, UiText(item.id, item.text), MenuOnOff(enabled));
            if (unlocked) style = MenuToggleStyle(enabled);
        } else {
            wcscpy_s(label, UiText(item.id, item.text));
        }
        MenuRenumberItem(label, _countof(label), MenuRowDigit(i));
        ui.Line(y, style, label);
        y += MenuDesignLineH();
        if (toggle) y = SurfWrapDesign(y, ui.cHint, UiText(UiId::AssistLocal, L"    仅本地服主机可用"), MenuHintGap());
        if (item.action == MacroMenuAction::Edit)
            y = SurfWrapDesign(y, ui.cHint, UiText(UiId::MacroEditHint, L"    选择预设或录制键鼠操作，设置组合键、时间轴和触发条件。"), MenuHintGap());
    }
    ui.Footer();
}
