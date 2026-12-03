#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void ElimPaintHud();
void SpeedPaintHud();
void TimerPaintHud();

void RoundTimerOnStart();
void RoundTimerOnEnd();
DWORD RoundElapsedMs();

void SurfEnsureSpeedTimerFonts();
void ElimHudInvalidateSpeedTimerFonts();
void ElimHudInvalidateLayoutFonts();

bool ElimLineOn(int i);
void ElimSetLine(int i, bool on);
void ElimFormatLine(int which, wchar_t* buf, int cap);
const wchar_t* ElimPresetName();
const wchar_t* ElimNumStyleName();
const wchar_t* ElimTankModeName();