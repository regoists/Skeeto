#pragma once
#include "shared/skeeto_weapon_kind.h"

// Resolve ambiguous network classes against the model and, for a held rifle, the viewmodel.
int WeaponKindAtEntity(int wepIdx, const char* cn);
const char* WeaponEntModelNameDirect(int wepIdx);
bool WeaponEntHasDualPistols(int index);
// Kill feed may resolve a non-networked melee entity while watching another player.
void ReadMeleeStem(int wepIdx, char* out, int outN, bool forDeathEvent = false);
// Client reserve is local-only. Unavailable fields leave the caller's values unchanged.
void ReadWeaponAmmo(void* owner, int wepIdx, int kind, int* clip, int* ammo);
