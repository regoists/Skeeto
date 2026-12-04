#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void ClampNetGraphHud();
void NetGraphSettingsLoadEnd();
void NetGraphHudPaint();
void NetGraphHudNudgeScreen(int dx, int dy);
void NetGraphHudInvalidateFont();
void NetGraphHudClearSample();
void NetGraphSettingsResetDefaults();
void NetGraphHudApplyVanilla(bool enable);
float NetGraphHudLerpMsFrom(void* interpVar, void* ratioVar, void* rateVar);

int NetGraphHudMenuPageCount();
bool NetGraphHudMenuKey(int digit);
bool NetGraphHudMenuAdjust(int dir);
