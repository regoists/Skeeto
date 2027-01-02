#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"

int g_localUserId = -1;
static DWORD g_lastLocalUidRefreshAt = 0;

int EngPlayerForUserID(int id) {
	using Fn = int(__thiscall*)(void*, int);
	return ((Fn)VGet(g_engine, 9))(g_engine, id);
}

bool EngPlayerInfo(int ent, PlayerInfo* out) {
	if (!out || !g_engine || ent <= 0 || ent > 64) return false;
	if (!IfaceAlive(g_engine)) return false;
	using Fn = bool(__thiscall*)(void*, int, PlayerInfo*);
	auto fn = (Fn)VGet(g_engine, 8);
	if (!fn || !IsExec((void*)fn)) return false;
	return fn(g_engine, ent, out);
}

void InvalidateLocalUserId() {
	g_localUserId = -1;
	g_lastLocalUidRefreshAt = 0;
}

void RefreshLocalUserId() {
	DWORD now = GetTickCount();
	// EngPlayerInfo is expensive — shotgun fires 8–10 bullet_impact/hurt per shot.
	if (g_localUserId > 0 && g_lastLocalUidRefreshAt && now - g_lastLocalUidRefreshAt < 1000)
		return;
	g_lastLocalUidRefreshAt = now;
	int local = EngLocal();
	if (local <= 0) return;
	PlayerInfo pi{};
	if (EngPlayerInfo(local, &pi) && pi.userid > 0) {
		if (pi.userid != g_localUserId) {
			Log("localUserId %d -> %d (ent=%d name=%.32s)", g_localUserId, pi.userid, local, pi.name);
			g_localUserId = pi.userid;
		}
	}
}
