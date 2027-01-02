#pragma once
#include "nativeui/skeeto_nativeui_config.h"
#include <Windows.h>
#include <atomic>

extern std::atomic_uint g_nativeUiRevision[2];
extern std::atomic_uint g_nativeUiWanted;
extern std::atomic_int g_nativeUiStatus[2]; // 0 off, 1 waiting, 2 active, 3 ABI unavailable, 4 fault/font failure.
extern std::atomic_uint g_nativeUiBindings[2]; // Published control/capability mask for the user-facing status command.

// Config copies are taken under the state lock. Only an interactive edit
// schedules persistence. Loading and resetting the registry never do.
sknativeui::Config NativeUiConfig(int target);
void NativeUiApplyEdit(int target, const sknativeui::Config& c);

// Paint owns native panel and font state. The host owns the map-entry timestamp.
void NativeUiPaintPump(int mode, const std::atomic<DWORD>& mapEntryAt);
