#pragma once
#include "shared/skeeto_perf_guard_externs.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "platform/skeeto_cache_offload.h"
#include <Windows.h>
#include <atomic>

extern bool g_cacheOffloadLaunch;
extern std::atomic_bool g_cacheOffloadReportRequested;
extern std::atomic_bool g_paintGameUiVisible;
extern DWORD g_crashGuardClearDecalsLastAt;
extern bool g_crashGuardClearDecalsImmediate;

bool CmdLineHasFlag(const char* flag);
bool MemoryHudReadDc(unsigned* used, unsigned* limit);
bool UnlockConCommand(const char* name, int clearFlags, int setFlags);
void EngClientCmdUnrestricted(const char* cmd);
bool LocalBugTeleport();