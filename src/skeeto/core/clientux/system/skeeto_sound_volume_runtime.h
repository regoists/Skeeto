#pragma once
#include <Windows.h>
#include <atomic>
void InstallSoundVolumeInternalHook();
void InstallSoundStartVolumeHook();
void InstallGunfireVolumeHook();
// Paint only. Includes the non-atomic EmitSound VMT fallback.
bool SoundVolumeHooksLive();
extern std::atomic_bool g_soundStartHooked;
