#pragma once
// Symbols still owned by the bus. Included only by the bus and skeeto_ui_reload.cpp.
#include <Windows.h>
#include "hud/world/skeeto_director_phase_hud.h"

bool CmdLineHasFlag(const char* flag);
HWND FindGameWindow();
extern HWND g_gameHwnd;
void ElimInvalidateFont();
void MenuShellInvalidateFont();

extern unsigned long g_hudFont;
extern unsigned long g_hudSubFont;
extern unsigned long g_menuFont;
extern int g_menuFontTall;
extern bool g_sktUiReloadRequest;
extern bool g_sktUiVideoRequest;
