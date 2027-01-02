#pragma once
#include "bus/skeeto_game_window.h"

// Synthetic host for consumers that must not discover desktop windows.
static HWND testGameWindow{};
HWND ResolveGameWindow(GameWindowLookup) { return testGameWindow; }
