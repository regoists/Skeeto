#pragma once
#include <Windows.h>
#include <atomic>
#include "hud/world/skeeto_finale_rescue_hud.h"
extern void* g_engine;
extern std::atomic_bool g_run;
bool SkeetoFeaturesOn();
bool HudWantsDraw(bool opt, int page);
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
bool IdleSwapDeferEntityHud(bool preview);
void Log(const char* fmt, ...);
