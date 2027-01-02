#pragma once
// Shared runtime hooks for Phase E hub menu TUs (paint/key); not a feature settings dump.
#include <atomic>

enum class LogState { Off, Pending, Active, Failed, Limit };
LogState RuntimeLogState();
LogState LastLogEnd();
void RequestLogMode(int mode);
void LogOpenIfEnabled();
void LogClose();
extern int g_debugLogLaunch;
extern int g_optDebugLog;

inline constexpr int kDissMsStep = 50;

void SilentSiClear(bool inGame);
bool SilentSiPrepareSounds();

extern int g_wmsMenuSel;

bool OverlayHudEditPage(int page);
