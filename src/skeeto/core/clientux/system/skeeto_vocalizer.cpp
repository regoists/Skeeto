#include "clientux/system/skeeto_vocalizer.h"
#include "clientux/system/skeeto_netvars.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_host.h"
#include <Windows.h>
#include <cstdio>

bool g_optVocalizerAuto = false;

namespace {
// Wheel prefix per canonical survivor index: Nick, Rochelle, Coach, Ellis, Bill, Zoey, Francis, Louis.
constexpr char kWheel[] = { 'N', 'R', 'C', 'E', 'B', 'Z', 'F', 'L' };
int g_applied = -1;
DWORD g_next = 0;

void ApplyWheels(int who) {
	for (int i = 1; i <= 9; ++i) {
		char cmd[64];
		sprintf_s(cmd, "alias +ch%d \"+mouse_menu %c%d\"", i, kWheel[who], i);
		EngClientCmdUnrestricted(cmd);
	}
}
}

int VocalizerSurvivor() {
	if (!EngInGame()) return -1;
	void* me = EntGet(EngLocal());
	if (!me || !EntReadable(me)) return -1;
	int team = 0, raw = -1;
	if (g_offTeam < 0 || !EntRead(me, g_offTeam, &team) || team != 2) return -1;
	if (g_offSurvivorCharacter >= 0) EntRead(me, g_offSurvivorCharacter, &raw);
	const int who = TeamHudResolveAvatarProp(me, raw, nullptr);
	return who >= 0 && who < 8 ? who : -1;
}

void VocalizerTick() {
	if (!g_optVocalizerAuto || !EngInGame()) { g_applied = -1; return; }
	const DWORD now = GetTickCount();
	if (g_next && LONG(now - g_next) < 0) return;
	g_next = now + 500u;
	const int who = VocalizerSurvivor();
	if (who < 0 || who == g_applied) return;
	ApplyWheels(who);
	g_applied = who;
}
