#pragma once
// Paired switches owned by no_corpse. Each group can hide or dissolve, never both.
extern bool g_optClientNoCorpseSi;
extern bool g_optClientNoCorpseCi;
extern bool g_optClientCorpseDissolve;
extern bool g_optClientCorpseDissolveCi;

bool ClientUxIsPlayerSlot(int idx);
bool ClientUxIsPlayerPawnClass(const char* name);
bool ClientUxIsClientRagdollClass(const char* name);
bool ClientUxIsInfectedRagdollClass(const char* name);
// Paint/game thread only.
void ClientUxFireDestroyRagdolls();
