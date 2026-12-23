#pragma once
// Kill feed HUD — true TU API (defs in skeeto_killfeed_mod.cpp).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

void KillFeedSettingsResetDefaults();
void KillFeedClear();
void KillFeedPaint();
// Newest first. Borrowed strings are only valid during this Paint.
struct KillFeedEntry {
	const wchar_t *attacker, *victim;
	DWORD age;
	int weapon;
	bool local, headshot, infected;
	int victimKind;
	char melee[40];
};
int KillFeedBindVictimPortrait(int kind);
bool KillFeedRecent(int index, DWORD now, KillFeedEntry& out);
void KillFeedOnPlayerDeath(void* ev);
void KillFeedOnWitchKilled(void* ev);
void KillFeedOnGoldEvent(void* ev, const char* name);
void KillFeedMarkChargeBreak(int victimUid, int attackerUid);
void KillFeedMarkHunterHead(int victimUid, int attackerUid);
void KillFeedMarkJockeyHead(int victimUid, int attackerUid);
void KillFeedRecordTick();
void KillFeedResetPos();
void KillFeedNudgeScreen(int dx, int dy);
void ClampKillFeed();
void KillFeedCopyUtf8(wchar_t* dst, int cap, const char* utf8);

extern bool g_optKillFeed; // kill list HUD; event ingest only
extern int g_optKillFeedStyle; // 0 classic glass / 1 CS2 comic
extern bool g_killFeedAbs;
extern int g_killFeedAlign;
extern int g_killFeedOffX;
extern int g_killFeedOffY;
extern int g_killFeedScale;
extern int g_killFeedSiLang; // 0=English, 1=Chinese, 2=follow UI.
extern int g_killFeedSide; // 0 right, 1 left. Default matches the current right edge.
extern int g_killFeedIconStyle; // 0=clear silhouette, 1=game/mod HUD icons, 2=game/mod mirrored (default; matches pre-3-way look)
extern bool g_killFeedIconModeLoaded; // INI had killfeed_icon_mode: ignore legacy killfeed_icon_style
