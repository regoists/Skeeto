#pragma once
#include <Windows.h>

// Borrowed game window. FindGameWindow does not create or own an HWND.
extern HWND g_gameHwnd;
HWND FindGameWindow();
