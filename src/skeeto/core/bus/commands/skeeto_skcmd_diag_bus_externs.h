#pragma once
#include <Windows.h>
#include <atomic>

extern std::atomic_bool g_mapEnterCvarReapplyPending;
extern unsigned g_texXhairInvalidations;
extern DWORD g_overlayClearAt;

DWORD OverlayUiLastShutdownWait();
