#include "bus/helpers/skeeto_event_player.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_event_fields.h"

int EventPlayerSlot(void* ev, const char* key, const char* fallbackKey) {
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
