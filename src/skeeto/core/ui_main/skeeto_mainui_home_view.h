#pragma once

#include "ui_main/skeeto_mainui_layout_types.h"

struct MainUiHitList;

constexpr int kMainUiCustomItemAction = 330;
constexpr int kMainUiCustomItemMax = kMainUiCustomServerPageSize;

// Registration, drawing, sliders and server queries share the page selected by dispatch.
struct MainUiCustomPage {
	int menu = -1;
	MainUiFlyoutGrid grid{};
	int rows[kMainUiCustomItemMax]{};
	int count = 0;
	int next = 0;
	bool paged = false;
};
extern const MainUiCustomPage& g_mainUiCustomPage;

MainUiLayoutSlot* MainUiLayoutFind(int id);
bool MainUiCustomSlider(int action);
void MainUiCustomSliderSet(int action, float fraction, int direction, bool throttled, bool final);
bool MainUiPlaybackSlider(int action);
void MainUiPlaybackStep(int action, int direction);
int MainUiSlotHeight(int action, int height, int bodyFontPx, bool titleOverride = false);
void MainUiDrawSlot(const MainUiLayoutSlot& slot, int x, int y, int w, int h, MainUiHitList* registration,
	int hoverId, int inputId = -1, const wchar_t* titleOverride = nullptr, unsigned titleVersion = 0);
void MainUiDrawLayout(MainUiHitList* registration);
void MainUiDrawCustomFlyout(MainUiHitList* registration);

bool MainUiElementVisible(int action);
const wchar_t* MainUiElementText(int action);
void MainUiDrawElement(const MainUiLayoutSlot& slot, int x, int y, int w, int h);
void MainUiDrawAccentLine(const MainUiLayoutSlot& slot, int x, int y, int w, int h);
void MainUiDrawFriends(const MainUiLayoutSlot& slot, int x, int y, int w, int h, MainUiHitList* registration);
