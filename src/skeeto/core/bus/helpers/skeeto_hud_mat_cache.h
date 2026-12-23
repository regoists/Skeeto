#pragma once
#include <Windows.h>
#include <cstdint>

// Surface HUD material cache. skeeto_surf_helpers.cpp owns the storage and lifetime.

constexpr int kHudMatMax = 256;
struct HudMatCache {
	char name[72];
	int id;
	int tw;
	int th;
	uint8_t probeMisses;
	bool retry;
	// Unused: LevelInit drops every id. Kept so cache records stay POD-stable.
	bool rebind;
};

void HudMatOnLevelInit();

// The Paint hook resets these two at frame start.
extern int g_hudMatCreatesThisPaint;
extern bool g_hudMatTouchedThisPaint;

// Surface reload invalidation and diagnostics.
extern HudMatCache g_hudMat[kHudMatMax];
extern int g_hudMatN;
extern int g_hudMatCreateTotal;
extern int g_hudMatInvalidations;
extern unsigned int g_surfTextureDrawFaults;
extern unsigned int g_surfTextureQueryFaults;
extern unsigned int g_surfTextureCreateFaults;
