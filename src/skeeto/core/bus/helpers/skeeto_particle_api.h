#pragma once

// The host resolves both client callbacks before it publishes g_ready.
using DispatchParticleFn = void(__cdecl*)(const char*, float*, float*, int, int, int);
using PrecacheParticleFn = int(__cdecl*)(const char*);

extern DispatchParticleFn g_dispatch;
extern PrecacheParticleFn g_precache;
