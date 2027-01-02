#pragma once

#include <Windows.h>
#include <atomic>

// Paint publishes individual observations. Readers must not assume a group
// of atomic samples represents the same frame.
extern std::atomic<DWORD> g_paintLastDtMs;
extern std::atomic_bool g_mapEnterGameThreadResetPending;
extern std::atomic_bool g_mapEnterCvarReapplyPending;

extern std::atomic<bool> g_paintConnected;
extern std::atomic<bool> g_paintInGame;
extern std::atomic<bool> g_paintLoading;
extern std::atomic<bool> g_paintGameUiVisible;

// Full Paint, after the original renderer has returned.
void PaintCacheLocalPawn();
