#pragma once
#include <Windows.h>
#include <atomic>

constexpr int kHoldSemiRateDefault = 2;

extern bool g_optClientHoldSemiFire;
extern bool g_optClientHoldSemiAac;
extern bool g_optShotgunReloadPump;
extern bool g_optShotgunReloadAuto;
extern int g_holdSemiRate;
extern std::atomic<bool> g_paintGameUiVisible;
extern std::atomic_bool g_holdSemiHookAlive;
