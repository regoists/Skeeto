#pragma once
#include <Windows.h>

// Numbered-menu input, legacy Win32 overlay, and the Paint/worker tick.
// While a GDI window exists, this TU calls MenuPaintEngine.
void MenuPollPaintKeys();
void MenuTick();
void MenuCancelHudHold();
void MenuProcessKey(int digit);
void MenuDestroyWindow();
void MenuForceClose();
void MenuToggle();
void MenuOpenPage(int target);
void MenuShellApplyLayeredAlpha();

extern HDC g_menuPaintDc;
extern DWORD g_menuPaintTid;
