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
void MenuOpenPage(int target);
