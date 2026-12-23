#pragma once

#include <atomic>
#include "clientux/combat/skeeto_throw_notice.h"

extern void* g_engine;
extern void* g_surf;
extern bool g_menuVisible;
extern bool g_menuParked;
#include "menu/shell/skeeto_menu_navigate.h"
extern int g_menuPage;
extern std::atomic_bool g_run;
extern std::atomic<bool> g_paintInGame;
extern std::atomic<bool> g_paintLoading;
extern bool g_hudPostMissionQuiet;

bool SkeetoFeaturesOn();