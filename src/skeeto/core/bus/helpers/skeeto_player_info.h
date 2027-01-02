#pragma once

#include <cstddef>

struct PlayerInfo {
	char pad0[0x8];
	char name[32];
	int userid;
	char pad1[0x150];
};
static_assert(offsetof(PlayerInfo, pad1) == 44, "unexpected L4D2 PlayerInfo layout");
inline bool PlayerInfoIsBot(const PlayerInfo& pi) {
	return (unsigned char)pi.pad1[72] != 0;
}

bool EngPlayerInfo(int ent, PlayerInfo* out);
int EngPlayerForUserID(int id);

extern int g_localUserId;
void InvalidateLocalUserId();
void RefreshLocalUserId();
