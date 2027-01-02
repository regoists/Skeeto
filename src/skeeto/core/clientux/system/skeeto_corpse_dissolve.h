#pragma once
// Client-only corpse dissolve: settings values, pending/active effects and rag clean.
// Persisted in the no_corpse settings section. Game thread only.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

extern bool g_optClientDissolveRagClean;
extern int g_optClientDissolveType;
extern int g_optClientDissolveMs;

bool DissSiWanted();
bool DissCiWanted();
bool DissAnyWanted();
// kind: 1 = SI/Tank, 2 = common infected, 3 = Witch.
void DissEnqueue(int kind, int id, int playerUserId = 0);
void ClientUxDissolvePump();
void ClientUxToggleDissolveRagClean();
void ClientUxResetDissolveRagCleanTimer();
void ClientUxDissolveRagCleanPump();
void ClientUxDissolveDrop();
void ClientUxDissolveShutdown(bool restoreTargets);
void ClientUxDissolveOnPlayerSpawn(int userId);
bool ClientUxDissolveBackendFailed();
struct DissolveStats {
	unsigned queued, attached;
};
DissolveStats ClientUxDissolveStats();
