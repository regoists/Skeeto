#pragma once

#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_game_window.h"
#include "settings/skeeto_overlay_hud_settings.h"
#include "view/skeeto_xhair_style.h"
#include <Windows.h>
#include <atomic>

extern std::atomic_bool g_run;
extern std::atomic_bool g_paintInGame;
extern std::atomic_bool g_paintLoading;
extern std::atomic_bool g_paintGameUiVisible;
extern std::atomic_bool g_hudTransitionQuiet;
extern void* g_engine;

void Log(const char* fmt, ...);
void CrashMark(int bc);
HWND FindGameWindow();
bool SkeetoFeaturesOn();
bool SurfGetScreenSize(int* w, int* h);
