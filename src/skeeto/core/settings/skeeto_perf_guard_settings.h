#pragma once
#include "shared/skeeto_client_perf_types.h"

extern const bool (&g_optClientPerf)[kClientPerfGroupCount];
void ClientPerfToggleGroup(ClientPerfGroup group);

extern const bool& g_optClientAutoClearDatacache;

struct CrashGuardSettings {
	int cacheMb = 0, indexCount = 0;
	bool autoClearDecals = false;
	int clearDecalsInterval = 60;
};
extern const CrashGuardSettings& g_crashGuard;

enum class CrashGuardLimit { Datacache, IndexBuffer };
void CrashGuardCycleLimit(CrashGuardLimit limit, int direction);
void CrashGuardToggleDecalCleanup();
void CrashGuardCycleDecalInterval(int direction);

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
