#pragma once
#include <Windows.h>
#include <atomic>
#include "hud/satellite/skeeto_adren_shove_hud.h"
extern int g_offAdrenalineActive;
extern int g_offShovePenalty;
extern int g_offNextShoveTime;
extern void* g_engine;
extern void* g_entlist;
extern std::atomic_bool g_run;
bool SkeetoFeaturesOn();
bool HudWantsDraw(bool opt, int page);
bool HudMenuPage(int page);
bool HudLayoutPeer(bool opt, int page);
bool MenuEnsureSurf();
bool EngInGame();
bool EngDrawingLoading();
bool IdleSwapDeferEntityHud(bool preview);
int EngLocal();
void* EntGet(int index);
bool EntReadable(void* ent);
bool PtrCommitted(const void* p);
float EngClientCurTime();
void* CvarFind(const char* name);
bool CvarReadPair(void* var, int* n, float* f);
int CvarGetIntRange(const char* name, int lo, int hi, int def);
int ConVarReadIntBounded(void* var, int lo, int hi);
const char* ReadMpGamemode();
void AdrenHudInvalidateFont();
void ShoveHudInvalidateFont();
