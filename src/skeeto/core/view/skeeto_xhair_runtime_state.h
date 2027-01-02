#pragma once

#include "bus/skeeto_game_window.h"
#include "settings/skeeto_overlay_hud_settings.h"
#include "view/skeeto_xhair_style.h"
#include <Windows.h>
#include <atomic>

extern std::atomic_bool g_hudTransitionQuiet;

void CrashMark(int bc);
HWND FindGameWindow();
