#pragma once

namespace skeeto_cache { enum class Status; }

struct CrashGuardStatusText {
	wchar_t cache[160]{};
	wchar_t index[160]{};
};

void CrashGuardBootstrap();
void CrashGuardGamePump();
void CrashGuardRestoreIndexEntry();
void CrashGuardResetDecalSchedule();
void CrashGuardDescribeState(CrashGuardStatusText& text);
void SkCmd_CrashGuardStatus(int* userData);

// The launch choice stays fixed until restart. Menu changes affect the
// saved preference and optional HUD timing during this session.
extern bool g_cacheOffloadLaunch;
void CacheOffloadBootstrap(const wchar_t* gameRoot);
void CacheOffloadGamePump();
void CacheOffloadRequestReport();
const wchar_t* CacheOffloadStateName(skeeto_cache::Status status);
void SkCmd_CacheStatus(int* userData);
void SkCmd_CacheReclaim(int* userData);
