#pragma once
#include <Windows.h>

struct SilentSiSettings {
	bool enabled = false;
	bool proximity = true;
	int source = 0;
};

extern SilentSiSettings g_silentSiSettings;

void SilentSiToggle();
void SilentSiToggleProximity();
void SilentSiCycleSource();
void SilentSiOnLevelInit();
void SilentSiOnPlayerSpawn(void* ev);
void SilentSiClear(bool suppressExisting = false);
void SilentSiTick();
bool SilentSiPlayerSpanReadable(void* entity);

extern bool g_optClientSiSpawnHud;
extern bool g_optClientSiProximityHud;
extern int g_siWarnStyle;
extern bool g_siWarnAbs;
extern int g_siWarnAlign;
extern int g_siWarnOffX;
extern int g_siWarnOffY;
extern int g_siWarnScale;

void SilentSiWarningHudPaint();
void ClampSiWarningHud();

void SilentSiDrawWarningIcon(int zc, bool proximity, int cx, int cy, int scale, int alpha,
	COLORREF colorOverride = CLR_INVALID);
