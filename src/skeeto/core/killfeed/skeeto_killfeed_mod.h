#pragma once
// Kill feed HUD — true TU API (defs in skeeto_killfeed_mod.cpp).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void KillFeedSettingsResetDefaults();
void KillFeedClear();
void KillFeedPaint();
void KillFeedOnPlayerDeath(void* ev);
void KillFeedOnWitchKilled(void* ev);
void KillFeedOnGoldEvent(void* ev, const char* name);
void KillFeedMarkChargeBreak(int victimUid, int attackerUid);
void KillFeedMarkHunterHead(int victimUid, int attackerUid);
void KillFeedMarkJockeyHead(int victimUid, int attackerUid);
void KillFeedRecordTick();
void KillFeedResetPos();
void KillFeedNudgeScreen(int dx, int dy);
void KillFeedInvalidateFont();
void ClampKillFeed();
void KillFeedCopyUtf8(wchar_t* dst, int cap, const char* utf8);
