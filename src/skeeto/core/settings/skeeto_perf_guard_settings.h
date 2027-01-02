#pragma once
#include "shared/skeeto_client_perf_types.h"

extern bool g_optClientPerf[kClientPerfGroupCount];
extern bool g_optClientAutoClearDatacache;
extern int g_optCrashGuardCacheMb;
extern int g_optCrashGuardIndexCount;
extern bool g_optCrashGuardAutoClearDecals;
extern int g_optCrashGuardClearDecalsInterval;
// Startup takes one copy of enabled. The live HUD and the next launch use
// the current preferences; changing them does not touch the platform worker.
struct CacheOffloadSettings {
	bool enabled = false, hud = false;
	int font = 16, scale = 100;
	struct Position {
		int align = 1;
		bool absolute = false;
		int x = 24, y = 168;
	} position;
};
extern const CacheOffloadSettings& g_cacheOffload;

enum class CacheOffloadEdit { Toggle, ToggleHud, Scale, Font, ResetPosition };
void CacheOffloadApplyEdit(CacheOffloadEdit edit, int direction = 0);
