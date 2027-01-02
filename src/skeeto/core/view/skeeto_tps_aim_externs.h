#pragma once
// Bus-owned symbols consumed by skeeto_tps_aim.cpp.
#include <Windows.h>
#include "bus/skeeto_paint_thread.h"
#include <atomic>

extern std::atomic_bool g_hudTransitionQuiet;
extern bool g_idleViewArmed;
extern bool g_idleViewCapturePending;
