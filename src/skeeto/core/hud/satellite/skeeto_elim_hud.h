#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include "hud/shared/skeeto_director_bounds.h"

void ElimPaintHud(const DirectorHudBounds& bounds);
// Paint-owned checkpoint baseline. A pause does not reset it.
void ElimCkptPaintPump();
void ElimCkptResetSample();
void ElimOnChapterLoad(bool sameMap);
void ElimOnMissionLost();
void ElimCreditIdleKills(int common, int special, int witch, int tank);
float LocalHorizSpeed();
void SpeedPaintHud();
void TimerPaintHud();

void RoundTimerOnStart();
void RoundTimerOnEnd();
DWORD RoundElapsedMs();

void ElimHudInvalidateSpeedTimerDigits();
void ElimHudInvalidateSpeedTimerFonts();

int ElimCountAt(int which);
void ElimFormatLine(int which, wchar_t* buf, int cap);

void SpeedNudgeScreen(int dx, int dy);
void TimerNudgeScreen(int dx, int dy);
