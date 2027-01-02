#pragma once
#include <Windows.h>
#include <atomic>
#include "clientux/system/skeeto_throw_land_externs.h"

int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void ConEcho(const char* s);

extern std::atomic_bool g_paintInGame;
extern std::atomic_bool g_paintLoading;
extern std::atomic_bool g_mapEnterCvarReapplyPending;
extern unsigned g_texXhairInvalidations;
extern DWORD g_overlayClearAt;
extern std::atomic_uint32_t g_clientUiWaitFaults;
extern std::atomic_bool g_holdSemiHookAlive;

DWORD OverlayUiLastShutdownWait();
