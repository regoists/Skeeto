#pragma once
#include <Windows.h>
#include <atomic>
extern bool g_optCacheOffload;
extern bool g_cacheOffloadLaunch;
#include "menu/shell/skeeto_menu_navigate.h"
extern std::atomic_bool g_run;
extern std::atomic_bool g_uiEnglish;
extern void* g_engine;
bool SkeetoFeaturesOn();
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
