#pragma once
#include <Windows.h>
#include <atomic>

extern void* g_engine;
extern void* g_entlist;
extern std::atomic_bool g_run;

bool SkeetoFeaturesOn();
void SurfEnsureHudSubFont();
void ElimHudMarkFontDirty();
