#pragma once
#include <Windows.h>
#include <atomic>
#include "hud/satellite/skeeto_fire_gate_hud.h"

extern void* g_engine;
extern std::atomic_bool g_run;

bool SkeetoFeaturesOn();
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
