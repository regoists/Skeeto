#pragma once
#include "shared/ui_ids/escape.generated.h"

#include "settings/skeeto_escmenu_settings.h"
#include "ui_esc/skeeto_escui_editor.h"
struct EscUiSetupItem { UiToken label;const wchar_t* chinese;EscUiSetupAction action; };
static constexpr EscUiSetupItem kEscUiSetupItems[]={
    {UiId::EscUiEnabled,L"[1] 自定义 ESC 菜单 %s",EscUiSetupAction::Enabled},
    {UiId::EscUiTheme,L"[2] 视觉主题：%s",EscUiSetupAction::Theme},
    {UiId::EscUiMotion,L"[3] 主题动效（经典除外）%s",EscUiSetupAction::Motion},
    {UiId::EscUiAccent,L"[4] 悬停边框颜色：%s",EscUiSetupAction::Accent},
    {UiId::EscUiBackdrop,L"[5] 背景压暗 [%d%%]",EscUiSetupAction::Backdrop},
    {UiId::EscUiTitleFont,L"[6] 标题字号 [%d]",EscUiSetupAction::TitleFont},
    {UiId::EscUiBodyFont,L"[7] 按钮字号 [%d]",EscUiSetupAction::BodyFont},
    {UiId::EscUiEdit,L"[8] 编辑 ESC 布局",EscUiSetupAction::Edit},
    {UiId::EscUiShow,L"[9] 返回自定义 ESC 菜单",EscUiSetupAction::Show},
    {UiId::EscUiUseNative,L"[1] 本次使用原生 ESC 菜单",EscUiSetupAction::Native},
    {UiId::EscUiCvarRemember,L"[2] 会话钉跨启动记忆 %s",EscUiSetupAction::Remember},
    {UiId::EscUiCvarClear,L"[3] 清除已记忆的会话钉",EscUiSetupAction::Clear},
};

bool EscUiSetupMenuKey(int digit);
bool EscUiSetupMenuAdjust(int dir);

inline bool EscUiSetupChoice(EscUiSetupAction action) {
    return action >= EscUiSetupAction::Theme && action <= EscUiSetupAction::BodyFont;
}

struct MenuPagePaint;
void EscUiSetupMenuPaint(MenuPagePaint& ui);
