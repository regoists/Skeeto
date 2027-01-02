#pragma once

#include "ui_main/skeeto_mainui_layout_types.h"
#include "ui_main/skeeto_mainui_sliders.h"

constexpr int kMainUiCustomItemAction = 330;
constexpr int kMainUiCustomItemMax = 22;

MainUiLayoutSlot* MainUiLayoutFind(int id);
int MainUiCustomChildren(int* indices);
int MainUiCustomPageSize();
bool MainUiCustomSlider(int action);
void MainUiCustomSliderSet(int action, float fraction, int direction, bool throttled, bool final);
void MainUiCustomSliderDrag(int action, int x, bool final = false);
bool MainUiPlaybackSlider(int action);
void MainUiPlaybackStep(int action, int direction);
int MainUiSlotHeight(int action, int height, int bodyFontPx, bool titleOverride = false);
void MainUiDrawSlot(const MainUiLayoutSlot& slot, int x, int y, int w, int h, bool registration,
	int hoverId, int inputId = -1, int fontOverride = -1, const wchar_t* titleOverride = nullptr);
void MainUiDrawLayout(bool registration);
void MainUiDrawCustomFlyout(bool registration);

bool MainUiElementVisible(int action);
const wchar_t* MainUiElementText(int action);
void MainUiDrawElement(const MainUiLayoutSlot& slot, int x, int y, int w, int h);
void MainUiDrawAccentLine(const MainUiLayoutSlot& slot, int x, int y, int w, int h);
void MainUiDrawFriends(const MainUiLayoutSlot& slot, int x, int y, int w, int h, bool registration);
