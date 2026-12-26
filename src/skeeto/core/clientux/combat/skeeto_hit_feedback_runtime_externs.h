#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <atomic>

// Hit feedback, damage queues and health sampling share this state.
extern int g_hitDetectLogLeft;
extern std::atomic_bool g_hitDetectArmed;

extern DWORD g_suppressCommonHitUntil;
extern bool g_pendingCommonHit;
extern DWORD g_pendingCommonHitAt;
extern float g_lastImpactPos[3];
extern bool g_haveImpactPos;

extern int g_hpDropN;
extern std::atomic_bool g_hpDropsPending;
extern int g_damageEventCount;
extern std::atomic_bool g_damageEventsPending;

void FxHpCsEnsure();
bool HitModeSiAllowed();
bool HitModeCiAllowed();

extern CRITICAL_SECTION g_fxHpCs;
using DispatchParticleFn = void(__cdecl*)(const char*, float*, float*, int, int, int);
extern DispatchParticleFn g_dispatch;
const char* NormSoundSample(const char* relativePath);
