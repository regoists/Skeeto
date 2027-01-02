#include "clientux/system/skeeto_corpse_common.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_engine_commands.h"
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
	// CRagdollProp is a server/map entity, not evidence of an infected death.
	if (ClientUxIsInfectedRagdollClass(name)) return true;
	if (!_stricmp(name, "CCSRagdoll") || !_stricmp(name, "C_CSRagdoll")) return true;
	if (!_strnicmp(name, "C_ClientRagdoll", 15)) name += 15;
	else if (!_strnicmp(name, "CClientRagdoll", 14)) name += 14;
	else if (!_strnicmp(name, "client_ragdoll", 14)) name += 14;
	else return false;
	return !name[0] || ((name[0] == '1' || name[0] == '2') && !name[1]);
}

bool ClientUxIsInfectedRagdollClass(const char* name) {
	return name && (!_stricmp(name, "C_InfectedRagdoll") || !_stricmp(name, "CInfectedRagdoll"));
}
