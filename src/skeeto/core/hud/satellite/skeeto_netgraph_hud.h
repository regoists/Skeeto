#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void ClampNetGraphHud();
void NetGraphSettingsLoadEnd();
void NetGraphHudPaint();
void NetGraphHudSample();
void NetGraphHudCompact(wchar_t (&out)[96]);
void NetGraphHudNudgeScreen(int dx, int dy);
void NetGraphHudClearSample();
void NetGraphHudApplyVanilla(bool enable);
bool NetGraphHudRecentTiming(DWORD now, float& lerpMs, float& pingMs);

bool NetGraphHudMenuKey(int digit);
bool NetGraphHudMenuAdjust(int dir);
