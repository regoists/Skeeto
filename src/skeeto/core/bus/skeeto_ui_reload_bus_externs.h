#pragma once
// Symbols still owned by the bus. Included only by the bus and skeeto_ui_reload.cpp.
#include "bus/skeeto_game_window.h"
#include "hud/world/skeeto_director_phase_hud.h"

bool CmdLineHasFlag(const char* flag);
void ElimInvalidateFont();

extern unsigned long g_hudFont;
extern unsigned long g_hudSubFont;
extern bool g_sktUiReloadRequest;
extern bool g_sktUiVideoRequest;
