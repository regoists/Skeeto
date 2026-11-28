#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void ClampTankNoticeHud();
void TankSpawnNoticePaint();
void HordeNoticeTrigger();
void TankNoticeHudNudgeScreen(int dx, int dy);
void TankNoticeHudInvalidateFont();
