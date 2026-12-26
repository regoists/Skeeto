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
void ClientUxOnCorpsePlayerDeath(void* ev, const char* victimName, bool localKill);
void ClientUxOnCorpseWitchKilled(int victim);
void ClientUxClearNoCorpseTracks();
void ClientUxReleaseNoCorpseTracks();
void ClientUxDropNoCorpseKind(bool si);
void NoCorpseSettingsLoadBegin();
bool NoCorpseHadDissolveCiKey();
// True while any corpse limit holds a captured value to restore.
bool ClientUxCorpseLimitOwned();
// Persisted in the no_corpse settings section; applied by the force-cvar pins.
extern bool g_optIncapRoll;
extern bool g_optScorch;
