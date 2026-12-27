#pragma once

#include "shared/skeeto_ui_text.h"
#include "ui_main/skeeto_mainui_layout.h"

#include <Windows.h>

struct MainUiFlyItem {
	UiTextEntry title;
	const char* command;
	const char* mode;
	bool console = false;
	int quickLoadoutMapId = 0;
};

// Transient homepage control, outside the saved layout and custom flyout rows.
inline constexpr int kMainUiSupportAction = 352;
inline constexpr int kMainUiSupportFlyout = 15;

// Transient buttons shared by the settings rail and the editor. The persisted
// theme is the zero-based offset, never this action number.
inline constexpr int kMainUiFirstThemeAction = 560;
static_assert(kMainUiFirstThemeAction+kMainUiThemeCount<=580, "Appearance toggles start at 580");
inline constexpr bool MainUiThemeTab(int action) {
    return action>=kMainUiFirstThemeAction&&action<kMainUiFirstThemeAction+kMainUiThemeCount;
}
inline constexpr int kMainUiFirstAccentAction = 594;
inline constexpr int kMainUiAccentCount = 6;
inline constexpr int kMainUiMotionAction = 589;
const wchar_t* MainUiThemeLabel(int theme);
void MainUiDrawHome(bool registerButtons);
int MainUiFlyoutItems(MainUiFlyItem* items);

COLORREF MainUiAccentColor();
COLORREF MainUiBackdropColor(COLORREF accent);
