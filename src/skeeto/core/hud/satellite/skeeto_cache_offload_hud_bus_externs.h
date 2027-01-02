#pragma once
#include <Windows.h>
#include <atomic>
#include "menu/shell/skeeto_menu_navigate.h"
extern std::atomic_bool g_run;
extern std::atomic_bool g_uiEnglish;
extern void* g_engine;
bool SkeetoFeaturesOn();
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
