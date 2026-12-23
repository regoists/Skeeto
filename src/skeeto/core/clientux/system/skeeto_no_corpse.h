#pragma once
// No-corpse — true TU
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
void ClientUxPaintNoCorpse();
void ClientUxNoCorpseDestroyPump();
void ClientUxApplyNoCorpseCvars(bool force);
void ClientUxOnZombieDeath(void* ev);
void ClientUxClearNoCorpseTracks();
void ClientUxReleaseNoCorpseTracks();
void ClientUxDropNoCorpseKind(bool si);
void ClientUxTrackCorpse(int ent, DWORD holdMs, bool si);
void NoCorpseSettingsResetDefaults();
void NoCorpseSettingsLoadBegin();
bool NoCorpseHadDissolveCiKey();
// True while the shared global corpse limit holds a captured value to restore.
bool ClientUxCorpseLimitOwned();
// Persisted in the no_corpse settings section; applied by the force-cvar pins.
extern bool g_optIncapRoll;
extern bool g_optScorch;
