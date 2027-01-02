#include "ui_esc/skeeto_escui_actions.h"
#include "ui_esc/skeeto_escui_layout.h"
#include "settings/skeeto_hud_visibility.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/escape.generated.h"
#include "view/skeeto_xhair_style.h"

#include <Windows.h>

namespace skesc {
// .hud files store the row index as the action ID. Append new actions only.
// Only commands dispatched through InGameMainMenu belong in nativeCommand.
struct EscUiAction { UiToken label; const wchar_t* chinese; const char* nativeCommand=nullptr; };
static constexpr EscUiAction kEscUiActions[] = {
    {UiId::EscEdDecoration, L"仅显示文字"},
    {UiId::EscUiResume, L"继续游戏", "ReturnToGame"},
    {UiId::EscUiAudio, L"音频设置", "Audio"},
    {UiId::EscUiVideo, L"视频设置", "Video"},
    {UiId::EscUiKeyboard, L"键盘 / 鼠标", "KeyboardMouse"},
    {UiId::EscUiSkeeto, L"Skeeto 设置"},
    {UiId::EscUiExit, L"断开连接"},
    {UiId::EscUiNative, L"本次使用原生 ESC 菜单"},
    {UiId::EscUiIdle, L"闲置", "GoIdle"},
    {UiId::EscUiInvite, L"邀请好友", "InviteUI_Steam"},
    {UiId::EscUiBoot, L"踢出玩家", "BootPlayer"},
    {UiId::EscUiChapter, L"投票更换章节", "ChangeChapter"},
    {UiId::EscUiStats, L"统计与成就", "StatsAndAchievements"},
    {UiId::EscUiAddons, L"附加内容", "Addons"},
    {UiId::EscEdCommand, L"控制台命令"},
    {UiId::MainUiCvarSlider, L"ConVar 滑块"},
    {UiId::EscEdFlyout, L"飞出子菜单"},
    {UiId::EscEdPinnedSlider, L"ConVar 会话滑块 (skt_cvar)"},
    {UiId::EscUiVote, L"发起投票"},
    {UiId::EscUiQuit, L"快速退出"},
    {UiId::EscUiDifficulty, L"更改难度", "ChangeDifficulty"},
    {UiId::EscUiScenario, L"开始新战役", "ChangeScenario"},
    {UiId::EscUiRestart, L"重新开始战役", "RestartScenario"},
    {UiId::EscUiLobby, L"返回大厅", "ReturnToLobby"},
    {UiId::EscUiAllTalk, L"更改全局语音", "ChangeAllTalk"},
    {UiId::EscUiNativeVote, L"原生发起投票", "FlmVoteFlyout"},
    {UiId::EscServerInfo, L"局内服务器信息条"},
    {UiId::EscCvarPresets, L"ConVar 预设"},
    {UiId::EscBattleReport, L"近期战报"},
    {UiId::EscMapInfo, L"战役 / 关卡 / 建图代码"},
    {UiId::EscClock, L"世界时间"},
    {UiId::EscRoundTimer, L"本局计时"},
    {UiId::EscNativeOptions, L"选项", "FlmOptionsFlyout"},
};
static_assert(_countof(kEscUiActions)==kActionCount);

const char* NativeCommand(int action) {
    return kEscUiActions[action].nativeCommand;
}

const wchar_t* ActionLabel(int action) {
    const auto& item = kEscUiActions[action];
    return UiText(item.label, item.chinese);
}

const wchar_t* ItemLabel(const Item& item, wchar_t (&out)[128]) {
    const bool english = g_uiEnglish.load(std::memory_order_relaxed);
    const char* text = english && item.en[0] ? item.en : item.zh;
    if (text[0]) {
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, out, 128);
        return out;
    }
    // On the HUD, unnamed decorations use the menu title and pinned sliders
    // use the ordinary slider label. The editor keeps both actions distinct.
    if (item.action == kDecoration) return UiText(UiId::EscUiTitle, L"游戏菜单");
    return ActionLabel(item.action == kPinnedSlider ? kSlider : item.action);
}

CommandState ItemCommandState(const Item& item) {
    if (item.action != kCommand) return CommandState::None;
    const auto layer = [](bool hidden) {
        if (g_hudVisibility.pauseSampling)
            return hidden ? CommandState::HiddenPaused : CommandState::ShownPaused;
        return hidden ? CommandState::Hidden : CommandState::Shown;
    };
    if (!_stricmp(item.parameter, "skeeto_hud_toggle")) return layer(g_hudVisibility.hideCustom);
    if (!_stricmp(item.parameter, "skeeto_world_hud_toggle")) return layer(g_worldDisplay.hidden);
    if (!_stricmp(item.parameter, "skeeto_xhair_toggle"))
        return g_xhairSettings.hideAll ? CommandState::Hidden : CommandState::Shown;
    if (!_stricmp(item.parameter, "skeeto_hud_pause"))
        return g_hudVisibility.pauseSampling ? CommandState::Paused : CommandState::Running;
    return CommandState::None;
}

const wchar_t* StateLabel(CommandState state) {
    switch (state) {
    case CommandState::None: return L"";
    case CommandState::Shown: return UiText(UiId::EscStateShown, L"显示");
    case CommandState::Hidden: return UiText(UiId::EscStateHidden, L"隐藏");
    case CommandState::Running: return UiText(UiId::EscStateRunning, L"未暂停");
    case CommandState::Paused: return UiText(UiId::EscStatePaused, L"已暂停");
    case CommandState::ShownPaused: return UiText(UiId::EscStateShownPaused, L"显示 / 已暂停");
    case CommandState::HiddenPaused: return UiText(UiId::EscStateHiddenPaused, L"隐藏 / 已暂停");
    }
    return L"";
}
} // namespace skesc
