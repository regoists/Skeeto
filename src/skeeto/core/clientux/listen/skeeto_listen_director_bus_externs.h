#pragma once
#include "settings/skeeto_listen_local_settings.h"
#include "menu/shell/skeeto_menu_pages.h"
#include <Windows.h>
#include <atomic>

extern void* g_engine;
extern std::atomic_bool g_run;
#include "menu/shell/skeeto_menu_navigate.h"

bool SkeetoFeaturesOn();
bool MenuEnsureSurf();
bool ListenDetectHost();
const char* ReadMpGamemode();
void* FindCvarVar(const char* name);
void Log(const char* fmt, ...);
bool CvarReadPair(void* var, int* n, float* f);
bool PtrCommitted(const void* p);
uintptr_t FindPat(const char* mod, const char* pattern);
