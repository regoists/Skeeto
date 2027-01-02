#pragma once
#include <Windows.h>
#include <atomic>
#include "clientux/system/skeeto_throw_land_externs.h"

extern std::atomic_bool g_mapEnterCvarReapplyPending;
extern unsigned g_texXhairInvalidations;
extern DWORD g_overlayClearAt;
extern std::atomic_bool g_holdSemiHookAlive;

DWORD OverlayUiLastShutdownWait();
