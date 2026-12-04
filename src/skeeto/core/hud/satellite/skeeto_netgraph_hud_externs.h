#pragma once
#include <Windows.h>
#include <atomic>

extern bool g_optNetGraphHud;
extern int g_netGraphHudDetail;
extern bool g_netGraphHudAbs;
extern int g_netGraphHudAlign;
extern int g_netGraphHudOffX;
extern int g_netGraphHudOffY;
extern int g_netGraphHudFont;
extern int g_netGraphHudScale;
extern int g_netGraphHudLayoutFont;
extern unsigned long g_netGraphHudFontId;
extern int g_netGraphHudFontTall;
extern unsigned long g_netGraphHudFontSmId;
extern int g_netGraphHudFontSmTall;
extern void* g_engine;
extern std::atomic_bool g_run;
extern bool g_netGraphHudHaveNet;
extern float g_netGraphHudLerpMs;
extern float g_netGraphHudPingMs;
extern DWORD g_netGraphHudSampleAt;

bool SkeetoFeaturesOn();
