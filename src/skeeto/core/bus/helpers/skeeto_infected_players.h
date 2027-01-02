#pragma once

#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_memread.h"

// The caller holds the current entity list. Borrow each player only in this
// game/Paint call. Individual slots can be missing outside the PVS. Ghost
// filtering and the result limit belong to the consumer.
// False means no sample (required fields unavailable), not an empty roster.
template<class Visitor>
bool VisitLivingInfected(Visitor&& visit) {
	if (g_offTeam < 0 || g_offTeam > skmem::kEntFieldMaxOff ||
		g_offLifeState < 0 || g_offLifeState > skmem::kEntFieldMaxOff ||
		g_offZombieClass < 0 || g_offZombieClass > skmem::kEntFieldMaxOff)
		return false;

	for (int slot = 1; slot <= 32; ++slot) {
		void* player = EntGet(slot);
		if (!EntReadable(player) || !EntNetworkable(slot)) continue;
		int team, zombieClass;
		uint8_t life;
		if (!EntRead(player, g_offTeam, &team) || team != 3 ||
			!EntRead(player, g_offLifeState, &life) || life != 0 ||
			!EntRead(player, g_offZombieClass, &zombieClass))
			continue;
		if (!visit(slot, player, zombieClass)) break;
	}
	return true;
}
