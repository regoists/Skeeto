#pragma once

#include "hud/satellite/skeeto_hud.h"
#include <Windows.h>

constexpr int kSurvivorGetGlowColorVmt = 239;

using SurvivorGetGlowColorFn = void(__thiscall*)(void*, float*, float*, float*, float*);

extern void** g_survivorGlowVtable;
extern SurvivorGetGlowColorFn g_origSurvivorGetGlowColor;
extern void* g_survivorGlowHookEnt[kTeamHudMax];
extern int g_survivorGlowHookColor[kTeamHudMax];
extern DWORD g_survivorGlowNextAt;

bool SurvivorGlowWanted();
void SurvivorGlowConfigChanged();
void SurvivorGlowTick(bool force = false);
bool SurvivorGlowUnhook();