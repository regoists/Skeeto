#pragma once
// Facts shared by corpse clear and corpse dissolve: the no-corpse switches,
// pawn/ragdoll classification and the ragdoll destroy command.
extern bool g_optClientNoCorpseSi;
extern bool g_optClientNoCorpseCi;

bool ClientUxIsPlayerSlot(int idx);
bool ClientUxIsPlayerPawnClass(const char* name);
bool ClientUxIsClientRagdollClass(const char* name);
bool ClientUxIsInfectedRagdollClass(const char* name);
// Paint/game thread only.
void ClientUxFireDestroyRagdolls();
