#include "hud/world/skeeto_world_notice_players.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/engine/skeeto_netvars.h"
#include <cstdint>

void* WorldNoticeSurvivorPawn(int ent) {
	if (ent <= 0 || ent > kWorldNoticePlayerMax || ent == EngLocal()) return nullptr;
	void* e = EntGet(ent);
	if (!EntReadable(e) || g_offTeam < 0 || g_offTeam > 0x4000) return nullptr;
	const int* team = (const int*)((const uint8_t*)e + g_offTeam);
	return PtrCommitted(team) && *team == 2 ? e : nullptr;
}

bool WorldNoticeSurvivorEnt(int ent) { return WorldNoticeSurvivorPawn(ent) != nullptr; }
