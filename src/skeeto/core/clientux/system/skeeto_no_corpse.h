#pragma once
// No-corpse / dissolve — true TU
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
void ClientUxPaintNoCorpse();
void ClientUxNoCorpseDestroyPump();
void ClientUxApplyNoCorpseCvars(bool force);
void ClientUxDissolvePump();
void ClientUxDissolveRagCleanPump();
void ClientUxDissolveDrop();
void ClientUxDissolveShutdown(bool restoreTargets);
void ClientUxDissolveOnPlayerSpawn(void* ev);
void ClientUxOnZombieDeath(void* ev);
bool ClientUxDissolveBackendFailed();
void ClientUxClearNoCorpseTracks();
void ClientUxReleaseNoCorpseTracks();
void ClientUxDropNoCorpseKind(bool si);
void ClientUxTrackCorpse(int ent, DWORD holdMs, bool si);
bool ClientUxIsPlayerPawnClass(const char* name);
bool DissSiWanted();
bool DissCiWanted();
bool DissAnyWanted();
void NoCorpseSettingsResetDefaults();
void NoCorpseSettingsLoadBegin();
bool NoCorpseHadDissolveCiKey();
void DissCiHurtNote(int ent, void* ptr);
// True while the shared global corpse limit holds a captured value to restore.
bool ClientUxCorpseLimitOwned();
// Persisted in the no_corpse settings section; applied by the force-cvar pins.
extern bool g_optIncapRoll;
extern bool g_optScorch;
