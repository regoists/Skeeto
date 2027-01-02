#pragma once
#include <Windows.h>
#include <atomic>

// Borrowed game window. FindGameWindow does not create or own an HWND.
extern std::atomic<HWND> g_gameHwnd;
HWND FindGameWindow();
