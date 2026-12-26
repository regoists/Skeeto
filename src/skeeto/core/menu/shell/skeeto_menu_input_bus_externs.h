#pragma once
// Symbols still owned by the bus. Included only by the bus and the menu input TU.
#include <Windows.h>
#include <atomic>
#include "hud/satellite/skeeto_adren_shove_hud.h"
#include "hud/satellite/skeeto_fire_gate_hud.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_hud.h"

extern HWND g_gameHwnd;
extern std::atomic<bool> g_paintGameUiVisible;
extern std::atomic<DWORD> g_menuBracketPendingAt;
extern DWORD g_menuIgnoreOpenUntil;
extern DWORD g_menuCmdStamp;

int MenuPageSubCount(int page);
HWND FindGameWindow();
