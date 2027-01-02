#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include "ui_main/skeeto_mainui_layout_types.h"

struct MainUiEditorView {
    int width;
    int height;
    unsigned long bodyFont;
    int fontPx[4];
};

// The Paint host gates editing on input readiness and manages live controls.
bool MainUiEditorCopyLayout(MainUiLayoutSlot (&draft)[kMainUiLayoutMax], int& count, bool& decor);
void MainUiEditorEnterHome();
void MainUiEditorLeaveHome();
bool MainUiEditorUnderlay();
int MainUiEditorFocus();
void MainUiEditorSetFocus(int action);
int MainUiFocusStep(int direction);
bool MainUiMouse(int* x, int* y);
int MainUiHit(int x, int y);
void MainUiSound(bool select);

MainUiEditorView MainUiEditorGetView();
bool MainUiEditorResizeHit(int action, int x, int y);
COLORREF MainUiAccentColor();
COLORREF MainUiSlotColor(int preset);
const wchar_t* MainUiSlotTitle(const MainUiLayoutSlot& slot);
unsigned long MainUiElementFont(int pixels);
int MainUiElementPixels(const MainUiLayoutSlot& slot, float scale);
// Reused editor buffers and resized HFonts can change without changing identity.
void MainUiInvalidateTextFits();
void MainUiText(unsigned long font, int x, int y, COLORREF color, const wchar_t* text, int width,
    unsigned contentVersion = 0, int* drawnWidth = nullptr);
