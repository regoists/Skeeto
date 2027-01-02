#pragma once

// Bus-owned deps for listen_local runtime TU.
#include <Windows.h>
#include "bus/skeeto_paint_thread.h"
#include "clientux/listen/skeeto_listen_local.h"
#include <atomic>
#include "settings/skeeto_listen_local_settings.h"

inline bool ListenIsHost() { return g_listenHost.load(std::memory_order_relaxed); }

void EnsureServerGameHooks();
