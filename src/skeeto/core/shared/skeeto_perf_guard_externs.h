#pragma once
#include "shared/skeeto_client_perf_types.h"
#include <Windows.h>

extern bool g_optClientPerf[kClientPerfGroupCount];
extern bool g_optClientAutoClearDatacache;
extern int g_optCrashGuardCacheMb;
extern int g_optCrashGuardIndexCount;
extern bool g_optCrashGuardAutoClearDecals;
extern int g_optCrashGuardClearDecalsInterval;
extern bool g_optCacheOffload;
extern bool g_optCacheOffloadHud;
extern int g_cacheHudFont;
extern int g_cacheHudScale;
extern int g_cacheHudAlign;
extern bool g_cacheHudAbs;
extern int g_cacheHudOffX;
extern int g_cacheHudOffY;
extern DWORD g_crashGuardClearDecalsLastAt;
extern bool g_crashGuardClearDecalsImmediate;
extern bool g_clientPerfDirty;