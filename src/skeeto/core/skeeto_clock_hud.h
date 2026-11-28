#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void ClampClockHud();
void ClockPaintHud();
void ClockNudgeScreen(int dx, int dy);
void ClockInvalidateFont();
void ClockResetPos();

extern bool g_clockHudSawLayoutFont;
