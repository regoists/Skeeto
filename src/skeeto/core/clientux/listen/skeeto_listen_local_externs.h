#pragma once

// Bus-owned deps for listen_local runtime TU.
#include <Windows.h>
#include "bus/skeeto_paint_thread.h"
#include "clientux/listen/skeeto_listen_local.h"
#include <atomic>
#include "settings/skeeto_listen_local_settings.h"

extern char g_gameL4d2Dir[];
extern std::atomic<bool> g_paintConnected;

inline bool ListenIsHost() { return g_listenHost.load(std::memory_order_relaxed); }

void EnsureServerGameHooks();
