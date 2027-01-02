#pragma once

#include <Windows.h>

// Only the cancellation signal crosses threads. Menu state belongs to Paint.
extern bool g_menuVisible;
extern bool g_menuParked;

void MenuWatchFocus(HWND game);
void MenuParkInput();
void MenuSuspendInput();
void MenuPollDialogFocus(unsigned request);
void MenuPollPaintKeys();
void MenuTick();
void MenuCancelHudHold();
void MenuProcessKey(int digit);
void MenuReturnFromSearch();
void MenuForceClose();
void MenuToggle();

// The binding hook pairs consumed presses with their releases. A bound bracket
// is only a pending fallback until the actual command arrives or Paint runs.
bool MenuOwnsKeyEvent(int keynum, int eventcode);
void MenuNoteBoundBracket(const char* binding);
void MenuToggleFromCommand();
void MenuOpenPage(int target);

// Paint has already validated the local chat request. It always opens the
// target, preserving the current focus and the keyboard binding's cooldown.
void MenuOpenFromChat(int target);
