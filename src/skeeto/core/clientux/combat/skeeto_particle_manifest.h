#pragma once
// Skeeto particle manifest detour (optional particle platform). The host parses
// the launch option and keeps the call sites and install timing.
#include <Windows.h>

// -1/-2: no valid command-line override; 0/1: force this process only.
void ParticleManifestSetLaunchOverride(int overrideValue);
int SkeetoParticlePlatformCmdOverride();
bool SkeetoParticlePlatformEffectiveEnabled();
// Wanted, and neither installed nor refused yet.
bool ParticleManifestHookPending();
void InstallSkeetoParticleManifestHook(bool necolaPresent, HMODULE necolaRuntime);
