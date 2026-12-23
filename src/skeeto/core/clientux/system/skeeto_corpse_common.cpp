#include "clientux/system/skeeto_corpse_common.h"
#include "bus/skeeto_proxy_bridge.h"
#include "bus/skeeto_host.h"
#include "shared/skeeto_fcvar_bits.h"
#include <cstring>

bool g_optClientNoCorpseSi = false;   // zero SI/Tank ragdoll cvars; never hide pawn slots
bool g_optClientNoCorpseCi = false;   // zombie_death exact CI/Witch hide + maxcount cvars

static constexpr int kNoCorpsePlayerSlotMax = 64;

bool ClientUxIsPlayerSlot(int idx) {
	return idx >= 1 && idx <= kNoCorpsePlayerSlotMax;
}

bool ClientUxIsPlayerPawnClass(const char* name) {
	if (!name || !name[0]) return false;
	// ViewModel class names embed "TerrorPlayer"; exclude before the substring check.
	if (strstr(name, "ViewModel")) return false;
	if (strstr(name, "TerrorPlayer") || strstr(name, "CSPlayer"))
		return true;
	if (!_stricmp(name, "C_BasePlayer") || !_stricmp(name, "CBasePlayer"))
		return true;
	return false;
}

// Paint/game thread only. ClientCmd silently drops this even after Unlock.
void ClientUxFireDestroyRagdolls() {
	UnlockConCommand("cl_destroy_ragdolls", 0, kFCvarClientCmdCanExecute);
	EngClientCmdUnrestricted("cl_destroy_ragdolls");
}

bool ClientUxIsClientRagdollClass(const char* name) {
	if (!name || !name[0]) return false;
	if (!_stricmp(name, "C_ClientRagdoll") || !_stricmp(name, "C_ClientRagdoll2"))
		return true;
	if (!_stricmp(name, "client_ragdoll") || !_stricmp(name, "client_ragdoll2"))
		return true;
	if (!_stricmp(name, "C_InfectedRagdoll") || !_stricmp(name, "CInfectedRagdoll"))
		return true;
	if (!_stricmp(name, "CCSRagdoll") || !_stricmp(name, "C_CSRagdoll"))
		return true;
	if (strstr(name, "Ragdoll") || strstr(name, "ragdoll"))
		return true;
	return false;
}

bool ClientUxIsInfectedRagdollClass(const char* name) {
	return name && (!_stricmp(name, "C_InfectedRagdoll") || !_stricmp(name, "CInfectedRagdoll"));
}
