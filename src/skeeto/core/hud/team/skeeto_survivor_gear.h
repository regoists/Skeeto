#pragma once
#include "shared/skeeto_weapon_kind.h"
#include <Windows.h>

// Inventory data only. A consumer can refresh the active gun's numbers on its own copy.
struct SurvivorGear {
	int wep;
	int side;
	int clip;
	int ammo;
	int sideClip; // secondary gun magazine (-1 if none / melee)
	int priWepIdx;
	int sideWepIdx;
	int nadeIdx, kitIdx, pillsIdx;
	int nade;
	bool nadeValid;
	int kit;
	int pills;
	char melee[24];
};

// Paint thread. Pass the sampled pawn's own userid, never its idle spectator's id.
void ReadSurvivorGear(void* pawn, int ent, int userid, SurvivorGear& gear, DWORD maxAgeMs);
// Ammo widgets additionally follow active-handle changes before the next inventory poll.
int ReadActiveLocalGear(void* pawn, int local, SurvivorGear& gear);
void ForgetSurvivorGear(int ent);
void ResetSurvivorGear();
