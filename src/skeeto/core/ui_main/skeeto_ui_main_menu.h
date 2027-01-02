#pragma once
#include "shared/ui_ids/main.generated.h"
#include "menu/shell/skeeto_menu_pages.h"

#include "ui_main/skeeto_mainui_preferences.h"
#include <atomic>

enum class MainUiSetupAction : unsigned char {
	ToggleEnabled,
	Theme,
	ToggleMotion,
	Accent,
	ShowHome,
	UseNative,
	ToggleFixedShortcuts,
};
struct MainUiSetupItem {
	UiToken labelId;
	const wchar_t* fallback;
	MainUiSetupAction action;
};
static constexpr MainUiSetupItem kMainUiSetupItems[] = {
	{UiId::MainUiEnabled, L"[1] 自定义主菜单 %s", MainUiSetupAction::ToggleEnabled},
	{UiId::MainUiTheme, L"[2] 视觉主题：%s", MainUiSetupAction::Theme},
	{UiId::MainUiMotion, L"[3] 主题动效（经典除外）%s", MainUiSetupAction::ToggleMotion},
	{UiId::MainUiAccentSetup, L"[4] 强调色 [%d / 6]", MainUiSetupAction::Accent},
	{UiId::MainUiShowHome, L"[5] 返回自定义主菜单（仅游戏主菜单）", MainUiSetupAction::ShowHome},
	{UiId::MainUiNativeSession, L"[6] 本次暂用原版主菜单", MainUiSetupAction::UseNative},
	{UiId::MainUiFixedSetup, L"[7] 固定 F3/F4/F5 快捷键 %s", MainUiSetupAction::ToggleFixedShortcuts},
};
static constexpr int MainUiSetupItemCount() {
	return static_cast<int>(sizeof(kMainUiSetupItems) / sizeof(kMainUiSetupItems[0]));
}
static constexpr bool MainUiSetupItemsUnique() {
	for (int i = 0; i < MainUiSetupItemCount(); ++i)
		for (int j = i + 1; j < MainUiSetupItemCount(); ++j)
			if (kMainUiSetupItems[i].action == kMainUiSetupItems[j].action) return false;
	return true;
}
static_assert(MainUiSetupItemCount() <= kMenuItemsPerPage, "main menu setup page exceeds the numbered row limit");
static_assert(MainUiSetupItemsUnique(), "duplicate main menu setup action");

bool MainUiSetupMenuKey(int digit);
bool MainUiSetupMenuAdjust(int dir);

struct MenuPagePaint;
void MainUiSetupMenuPaint(MenuPagePaint& ui);
