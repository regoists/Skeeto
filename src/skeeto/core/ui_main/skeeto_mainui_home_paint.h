#pragma once

#include "shared/skeeto_ui_text.h"

#include <Windows.h>

struct MainUiFlyItem {
	UiTextEntry title;
	const char* command;
	const char* mode;
	bool console = false;
	int quickLoadoutMapId = 0;
};

inline constexpr int kMainUiFirstThemeAction = 590;
inline constexpr int kMainUiFirstAccentAction = 594;
inline constexpr int kMainUiAccentCount = 6;
inline constexpr int kMainUiMotionAction = 589;
const wchar_t* MainUiThemeLabel(int theme);
void MainUiDrawHome(bool registerButtons);
int MainUiFlyoutItems(MainUiFlyItem* items);

COLORREF MainUiAccentColor();
COLORREF MainUiBackdropColor(COLORREF accent);