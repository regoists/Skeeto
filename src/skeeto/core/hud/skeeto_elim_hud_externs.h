#pragma once
#include <Windows.h>
#include <atomic>

extern void* g_engine;
extern void* g_entlist;
extern int g_offAbsVelocity;
extern std::atomic_bool g_run;
extern unsigned long g_hudFont;
extern int g_hudFontTall;
extern unsigned long g_hudSubFont;
extern int g_hudSubFontTall;
extern unsigned long g_hudLayoutFont;
extern int g_hudLayoutFontPx;
extern unsigned long g_hudLayoutSubFont;
extern int g_hudLayoutSubFontPx;

bool SkeetoFeaturesOn();
void SurfEnsureHudSubFont();
void ElimHudMarkFontDirty();