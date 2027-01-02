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
void SilentSiOnPlayerSpawn(int userId);
void SilentSiClear(bool suppressExisting = false);
void SilentSiTick();
bool SilentSiPlayerSpanReadable(void* entity);

struct SiWarningHudSettings {
	bool spawn = false;
	bool proximity = false;
	int style = 0; // Text or transparent icon.
	int scale = 100;
	struct Position {
		bool absolute = false;
		int align = 4, x = 0, y = 72;
	} position;
};
extern const SiWarningHudSettings& g_siWarningHud;

inline bool SilentSiWarningHudWanted() {
	return g_silentSiSettings.enabled && (g_siWarningHud.spawn || g_siWarningHud.proximity);
}

enum class SiWarningHudEdit : unsigned char { ToggleSpawn, ToggleProximity, CycleStyle, AdjustSize, ResetPosition };
void SiWarningHudApplyEdit(SiWarningHudEdit edit, int direction);
void SiWarningHudNudge(int dx, int dy);
void SiWarningHudPlace(int sw, int sh, int w, int h, int* x, int* y);
void SilentSiWarningHudPaint();
void ClampSiWarningHud();

void SilentSiDrawWarningIcon(int zc, bool proximity, int cx, int cy, int scale, int alpha,
	COLORREF colorOverride = CLR_INVALID);
