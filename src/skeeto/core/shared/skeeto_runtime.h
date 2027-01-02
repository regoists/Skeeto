#pragma once
#include <Windows.h>
#include <atomic>
#include <cstddef>

bool DebugLogWanted();
void Log(const char* fmt, ...);
// Only stable, non-personal event codes. Never pass user data.
void RuntimeEvent(const char* module, const char* event);
extern HMODULE g_self;
extern std::atomic_bool g_run;
extern std::atomic_bool g_ready;
void SkeetoGameRoot(char* out, size_t n);
