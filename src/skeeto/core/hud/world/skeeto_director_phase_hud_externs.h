#pragma once
#include <Windows.h>
#include <atomic>
#include "hud/world/skeeto_director_phase_hud.h"

extern void* g_engine;
extern std::atomic_bool g_run;

bool SkeetoFeaturesOn();
uintptr_t FindPat(const char* module, const char* pattern);
