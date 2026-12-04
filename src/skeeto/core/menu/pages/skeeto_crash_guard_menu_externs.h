#pragma once
#include "platform/skeeto_cache_offload.h"
#include <atomic>
#include <cstddef>

extern std::atomic<int> g_crashGuardCacheState;
extern std::atomic<int> g_crashGuardIndexState;
extern std::atomic_bool g_crashGuardCacheProtectionWarning;
extern std::atomic_bool g_crashGuardIndexProtectionWarning;
extern int g_optCrashGuardCacheMb;
extern int g_optCrashGuardIndexCount;
extern bool g_optCrashGuardAutoClearDecals;
extern int g_optCrashGuardClearDecalsInterval;
extern bool g_crashGuardClearDecalsImmediate;
extern DWORD g_crashGuardClearDecalsLastAt;
extern bool g_optCacheOffload;
extern bool g_optCacheOffloadHud;
extern int g_cacheHudScale;
extern int g_cacheHudFont;
extern int g_cacheHudAlign;
extern bool g_cacheHudAbs;
extern int g_cacheHudOffX;
extern int g_cacheHudOffY;

void CrashGuardMenuFormatState(int state, bool protectionWarning, wchar_t* output, size_t capacity);
void ClampCacheOffloadHud();
const wchar_t* CacheOffloadMenuStateName(skeeto_cache::Status status);