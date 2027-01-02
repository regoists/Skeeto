#pragma once

extern bool g_optTankRockNotice; // ability_use ability_throw ticket rail

void TankRockNoticePaint();
bool TankRockNoticeAnyLive();
void TankRockNoticeHudNudgeScreen(int dx, int dy);
void TankRockNoticeOnAbilityUse(void* ev);
void TankRockNoticeOnRockKilled();
void TankRockNoticeClearUser(int userId);
void TankRockNoticeClear();
