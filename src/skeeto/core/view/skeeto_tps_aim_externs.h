#pragma once
// Bus-owned symbols consumed by skeeto_tps_aim.cpp.
#include <Windows.h>
#include "bus/skeeto_paint_thread.h"
#include <atomic>

extern void* g_engine;
extern void* g_entlist;
extern void* g_trace;
extern void* g_cvar;
extern std::atomic<bool> g_run;
extern std::atomic<bool> g_mapEnterGameThreadResetPending;
extern std::atomic_bool g_hudTransitionQuiet;
extern bool g_hudPostMissionQuiet;
extern bool g_idleViewArmed;
extern bool g_idleViewCapturePending;
extern std::atomic_bool g_xhairHideScene;

bool SkeetoFeaturesOn();
bool EngGameUiVisible();
bool EngInGame();
bool EngDrawingLoading();
void Log(const char* fmt, ...);
void ConEcho(const char* msg);
const char* CmdArg(const int* cmd, int i);
int CmdArgC(const int* cmd);
void* CvarFind(const char* name);
int ConVarReadIntBounded(void* cvar, int lo, int hi);
void SurfDrawHudXhair();
bool SkeetoXhairSuppressed();
