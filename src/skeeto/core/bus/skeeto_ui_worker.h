#pragma once

#include <Windows.h>
#include <atomic>

extern HANDLE g_clientUiStopEvent;
extern std::atomic<unsigned> g_clientUiWaitFaults;
bool ClientUiNextMessage(MSG* msg, const std::atomic_bool& running);
