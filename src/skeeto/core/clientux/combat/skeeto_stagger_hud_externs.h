#pragma once
#include <Windows.h>
#include <atomic>

extern bool g_optStaggerHud;
extern int g_staggerHudStyle;
extern void* g_engine;
extern void* g_surf;
extern std::atomic_bool g_run;
