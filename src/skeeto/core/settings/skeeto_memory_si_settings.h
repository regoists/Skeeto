#pragma once

extern bool g_optSiPresenceTotal;
extern bool g_optSiPresenceSmoker;
extern bool g_optSiPresenceCommon;
extern bool g_siPresenceHudAbs;
extern int g_siPresenceHudAlign;
extern int g_siPresenceHudOffX;
extern int g_siPresenceHudOffY;
extern int g_siPresenceHudFont;
extern int g_siPresenceHudScale;
extern int g_siPresenceHudLayoutFont;

void ClampMemoryHud();
void ClampSiPresenceHud();

struct BossPresenceSettings {
	bool tank = false, witch = false, absolute = false;
	int x = 0, y = 182, font = 18, scale = 100;
};
extern BossPresenceSettings g_bossPresence;
