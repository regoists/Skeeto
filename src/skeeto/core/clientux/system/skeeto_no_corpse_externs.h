#pragma once
// Offsets / paint-loading state owned by client_runtime.
#include <Windows.h>
#include <atomic>
#include "settings/skeeto_listen_local_settings.h"

extern std::atomic<bool> g_paintLoading;
