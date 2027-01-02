#pragma once
#include "nativeui/skeeto_nativeui_config.h"
#include <atomic>

extern std::atomic_uint g_nativeUiRevision[2];

// Config copies are taken under the state lock. Only an interactive edit
// schedules persistence. Loading and resetting the registry never do.
sknativeui::Config NativeUiConfig(int target);
void NativeUiApplyEdit(int target, const sknativeui::Config& c);
