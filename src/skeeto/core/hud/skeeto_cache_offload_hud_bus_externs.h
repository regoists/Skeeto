#pragma once
#include <Windows.h>
#include <atomic>
extern bool g_optCacheOffload;
extern bool g_cacheOffloadLaunch;
extern bool g_optCacheOffloadHud;
extern int g_cacheHudFont;
extern int g_cacheHudScale;
extern int g_cacheHudAlign;
extern bool g_cacheHudAbs;
extern bool g_cacheHudDirty;
extern int g_cacheHudOffX;
extern int g_cacheHudOffY;
extern int g_menuPage;
extern std::atomic_bool g_run;
extern std::atomic_bool g_uiEnglish;
extern void* g_engine;
bool SkeetoFeaturesOn();
bool HudWantsDraw(bool opt, int page);
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
