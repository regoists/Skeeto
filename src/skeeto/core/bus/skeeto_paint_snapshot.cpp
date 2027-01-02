#include "bus/skeeto_paint_snapshot.h"
#include "bus/skeeto_paint_pawn.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_memread.h"
#include "clientux/loading/skeeto_load_chat.h"

std::atomic<bool> g_paintInGame{ false };
std::atomic<bool> g_paintConnected{ false };
std::atomic<bool> g_paintLoading{ false };

static PaintLocalPawn g_localPawn;
const PaintLocalPawn& g_paintPawn = g_localPawn;

void PaintCacheLocalPawn() {
	const bool connected = g_engine && EngConnected();
	const bool ingame = g_engine && EngInGame();
	const bool loading = EngDrawingLoading();
	g_paintConnected.store(connected, std::memory_order_relaxed);
	g_paintLoading.store(loading, std::memory_order_relaxed);
	g_paintInGame.store(ingame && !loading, std::memory_order_relaxed);
	LoadChatTimePump(loading, ingame, connected);
	const int local = ingame && !loading ? EngLocal() : 0;
	g_localPawn.index.store(local, std::memory_order_relaxed);
	int life = -1, team = -1, obs = -1;
	if (local > 0) {
		void* e = EntGet(local);
		uint8_t byte = 0;
		int value = 0;
		// Guarded copies: a pawn can disappear between a probe and a bare field read.
		if (EntRead(e, g_offLifeState, &byte)) life = (int)byte;
		if (EntRead(e, g_offTeam, &value)) team = value;
		if (EntRead(e, g_offObserverMode, &value)) obs = value;
	}
	g_localPawn.lifeState.store(life, std::memory_order_relaxed);
	g_localPawn.team.store(team, std::memory_order_relaxed);
	g_localPawn.observerMode.store(obs, std::memory_order_relaxed);
}
