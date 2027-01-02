#include "hud/team/skeeto_survivor_gear.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_weapon_readout.h"
#include "clientux/listen/skeeto_listen_local.h"
#include <cstdint>
#include <cstring>

namespace {
struct GearEntry {
	void* pawn;
	int userid;
	DWORD nextReadAt;
	SurvivorGear gear;
};

GearEntry inventory[33]{};
int activeSlot = 0;
int lastActiveHandle = 0;

void ScanInventory(void* pawn, SurvivorGear& gear) {
	gear = {};
	gear.clip = gear.ammo = gear.sideClip = -1;
	// Spectating still needs other players' loadouts for Tab; Team/Item HUD paint stays gated.
	if (!EntReadable(pawn)) return;
	int pri = TW_None, side = TW_None;
	int priIdx = 0, sideIdx = 0;
	if (g_offMyWeapons >= 0 && g_offMyWeapons <= 0x4000) {
		bool inventoryValid = true;
		for (int i = 0; i < 16; ++i) {
			int* ph = (int*)((uint8_t*)pawn + g_offMyWeapons + i * 4);
			if (!PtrCommitted(ph)) {
				inventoryValid = false;
				break;
			}
			const int idx = EntIndexFromHandle(*ph);
			if (idx <= 0) continue;
			void* wep = EntGet(idx);
			if (!EntNetworkable(idx) || !EntReadable(wep)) {
				// A just-thrown weapon can retain a stale handle for one snapshot.
				// It is not evidence that the whole owner inventory is unreadable.
				continue;
			}
			const char* wcn = EntNetClassName(idx);
			if (!wcn || !wcn[0]) {
				// Other slots may be transiently non-networked while inventory state
				// remains usable. Do not suppress a confirmed throwable disappearance.
				continue;
			}
			int k = WeaponKindAtEntity(idx, wcn);
			if (k == TW_None) continue;
			if (WeaponIsThrowable(k)) { gear.nade = k; gear.nadeIdx = idx; continue; }
			if (WeaponIsKit(k)) { gear.kit = k; gear.kitIdx = idx; continue; }
			if (WeaponIsPills(k)) { gear.pills = k; gear.pillsIdx = idx; continue; }
			if (WeaponIsSidearm(k)) {
				side = k;
				sideIdx = idx;
				if (k == TW_Melee)
					ReadMeleeStem(idx, gear.melee, 24);
				continue;
			}
			if (WeaponIsPrimary(k)) { pri = k; priIdx = idx; }
		}
		gear.nadeValid = inventoryValid;
	}
	if (pri != TW_None)
		ReadWeaponAmmo(pawn, priIdx, pri, &gear.clip, &gear.ammo);
	else if (side != TW_None)
		ReadWeaponAmmo(pawn, sideIdx, side, &gear.clip, &gear.ammo);
	if (side != TW_None && WeaponUsesPrimaryOrSideSlot(side))
		ReadWeaponAmmo(pawn, sideIdx, side, &gear.sideClip, nullptr);
	gear.priWepIdx = priIdx;
	gear.sideWepIdx = sideIdx;
	gear.wep = pri;
	gear.side = side;
}
}

void ResetSurvivorGear() {
	memset(inventory, 0, sizeof(inventory));
	activeSlot = lastActiveHandle = 0;
}

void ForgetSurvivorGear(int ent) {
	if (ent > 0 && ent < _countof(inventory)) inventory[ent].nextReadAt = 0;
}

void ReadSurvivorGear(void* pawn, int ent, int userid, SurvivorGear& gear, DWORD maxAgeMs) {
	if (ent <= 0 || ent >= _countof(inventory)) {
		ScanInventory(pawn, gear);
		return;
	}
	auto& entry = inventory[ent];
	const DWORD now = GetTickCount();
	// A shorter interval, e.g. a local suite taking over from TAB, may require an early refresh.
	const LONG remaining = static_cast<LONG>(entry.nextReadAt - now);
	if (entry.pawn != pawn || entry.userid != userid || !entry.nextReadAt
		|| remaining <= 0 || remaining > static_cast<LONG>(maxAgeMs)) {
		auto& fresh = entry.gear;
		ScanInventory(pawn, fresh);
		const int gunIndex = fresh.wep != TW_None ? fresh.priWepIdx : fresh.sideWepIdx;
		if (fresh.clip >= 0 && fresh.ammo < 0 && gunIndex > 0)
			fresh.ammo = ListenReadPlayerReserveAmmo(ent, gunIndex);
		const bool retryStem = fresh.side == TW_Melee && !fresh.melee[0];
		entry.pawn = pawn;
		entry.userid = userid;
		entry.nextReadAt = now + (retryStem ? 50u : maxAgeMs);
	}
	gear = entry.gear;
}

int ReadActiveLocalGear(void* pawn, int local, SurvivorGear& gear) {
	int handle = 0;
	if (g_offActiveWeapon >= 0 && g_offActiveWeapon <= 0x4000) {
		const int* active = (const int*)((const uint8_t*)pawn + g_offActiveWeapon);
		if (PtrCommitted(active)) handle = *active;
	}
	if (activeSlot != local || lastActiveHandle != handle) {
		ForgetSurvivorGear(local);
		activeSlot = local;
		lastActiveHandle = handle;
	}
	ReadSurvivorGear(pawn, local, g_localUserId, gear, 100u);
	return handle ? EntIndexFromHandle(handle) : 0;
}
