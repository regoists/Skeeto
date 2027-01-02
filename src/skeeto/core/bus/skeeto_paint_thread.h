#pragma once

#include <Windows.h>
#include <atomic>

// Published by the early and full EngineVGui Paint entries. Zero until the
// first Paint. This identifies the caller, it does not grant access to UI state.
extern std::atomic<DWORD> g_paintTid;
