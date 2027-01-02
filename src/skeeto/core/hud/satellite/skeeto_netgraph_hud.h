#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void NetGraphSettingsLoadEnd();
void NetGraphHudPaint();
void NetGraphHudSample();
void NetGraphHudCompact(wchar_t (&out)[96]);
void NetGraphHudNudgeScreen(int dx, int dy);
void NetGraphHudClearSample();
void NetGraphHudApplyVanilla(bool enable);
bool NetGraphHudRecentTiming(DWORD now, float& lerpMs, float& pingMs);

enum class NetGraphHudEdit : unsigned char { Toggle, CycleDetail, AdjustScale, AdjustFont, ResetPosition, ToggleTexture };
void NetGraphHudApplyEdit(NetGraphHudEdit edit, int direction);
