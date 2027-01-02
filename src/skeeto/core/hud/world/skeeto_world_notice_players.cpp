#include "hud/world/skeeto_world_notice_players.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "bus/engine/skeeto_netvars.h"

void* WorldNoticeSurvivorPawn(int ent) {
	if (ent <= 0 || ent > 64 || ent == EngLocal()) return nullptr;
	void* e = EntGet(ent);
	if (!EntReadable(e) || g_offTeam < 0 || g_offTeam > 0x4000) return nullptr;
	const int* team = (const int*)((const uint8_t*)e + g_offTeam);
	return PtrCommitted(team) && *team == 2 ? e : nullptr;
}

bool WorldNoticeSurvivorEnt(int ent) { return WorldNoticeSurvivorPawn(ent) != nullptr; }
