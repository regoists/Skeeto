#pragma once
// Corpse suppression, cvar ownership and per-group mode selection.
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

// Tank follows special infected. Witch follows common infected.
enum class CorpseGroup : unsigned char { Special, Common };
void ClientUxToggleNoCorpse(CorpseGroup group);
void ClientUxToggleCorpseDissolve(CorpseGroup group);
void NoCorpseSettingsLoadEnd();

// True while any corpse limit holds a captured value to restore.
bool ClientUxCorpseLimitOwned();
// Persisted in the no_corpse settings section; applied by the force-cvar pins.
extern bool g_optIncapRoll;
extern bool g_optScorch;
