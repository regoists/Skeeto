#pragma once
// Shared runtime hooks for Phase E hub menu TUs (paint/key); not a feature settings dump.
#include <atomic>

void BackgroundApplyConfig();
extern std::atomic_bool g_backgroundCoreInitialized;
extern std::atomic_bool g_backgroundShutdownPending;
extern void* g_backgroundVolumeVar;

void LogOpenIfEnabled();
void LogClose();
extern bool g_debugLogLaunch;
extern bool g_optDebugLog;

void ParrySoundRefreshList();
extern int g_viewRollAdjSel;