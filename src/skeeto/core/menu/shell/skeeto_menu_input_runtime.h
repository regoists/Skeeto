#pragma once

#include <Windows.h>

// Only the cancellation signal crosses threads. Menu state belongs to Paint.
void MenuWatchFocus(HWND game);
void MenuSuspendInput();
void MenuPollPaintKeys();
void MenuTick();
void MenuCancelHudHold();
void MenuProcessKey(int digit);
void MenuForceClose();
void MenuToggle();

// The binding hook pairs consumed presses with their releases. A bound bracket
// is only a pending fallback until the actual command arrives or Paint runs.
bool MenuOwnsKeyEvent(int keynum, int eventcode);
void MenuNoteBoundBracket(const char* binding);
void MenuToggleFromCommand();
void MenuOpenPage(int target);
