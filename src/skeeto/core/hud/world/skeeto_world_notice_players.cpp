#include "hud/world/skeeto_world_notice_players.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"

void* WorldNoticeSurvivorPawn(int ent) {
	if (ent <= 0 || ent > 64 || ent == EngLocal()) return nullptr;
	void* e = EntGet(ent);
	if (!EntReadable(e) || g_offTeam < 0 || g_offTeam > 0x4000) return nullptr;
	const int* team = (const int*)((const uint8_t*)e + g_offTeam);
	return PtrCommitted(team) && *team == 2 ? e : nullptr;
}

bool WorldNoticeSurvivorEnt(int ent) { return WorldNoticeSurvivorPawn(ent) != nullptr; }

int WorldNoticeEventPlayer(void* ev, const char* key, const char* fallbackKey) {
	if (!ev || !key) return 0;
	int uid = EvInt(ev, key);
	int ent = uid > 0 ? EngPlayerForUserID(uid) : 0;
	if (ent <= 0 && uid > 0 && uid <= 64) ent = uid;
	if (ent <= 0 && fallbackKey) {
		uid = EvInt(ev, fallbackKey);
		ent = uid > 0 ? EngPlayerForUserID(uid) : 0;
		if (ent <= 0 && uid > 0 && uid <= 64) ent = uid;
	}
	return ent;
}
