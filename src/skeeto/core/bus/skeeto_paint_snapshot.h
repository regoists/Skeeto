#pragma once

#include <Windows.h>
#include <atomic>

// Paint publishes individual observations. Readers must not assume a group
// of atomic samples represents the same frame.
extern std::atomic<DWORD> g_paintLastDtMs;
extern std::atomic<int> g_dbgLifeState;
extern std::atomic<int> g_dbgLocalTeam;
extern std::atomic<int> g_dbgObsMode;
extern std::atomic_bool g_mapEnterGameThreadResetPending;
extern std::atomic_bool g_mapEnterCvarReapplyPending;

extern std::atomic<bool> g_paintConnected;
extern std::atomic<bool> g_paintInGame;
extern std::atomic<bool> g_paintLoading;
extern std::atomic<bool> g_paintGameUiVisible;
extern std::atomic<int> g_dbgLocalEnt;
