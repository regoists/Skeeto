#include "ui_main/skeeto_mainui_current_server.h"

#include "bus/skeeto_world_state.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "ui_main/skeeto_mainui_layout_types.h"
#include "ui_main/skeeto_mainui_preferences.h"
#include "ui_main/skeeto_mainui_services.h"
#include "ui_main/skeeto_mainui_shell_state.h"

#include <atomic>
#include <cstdio>
#include <cstring>

namespace {
// Source serializes server_spawn with the other event callbacks. A Paint
// reader may still hold the last identity when a new server is announced.
// Prefer the other slot. A disconnect always advances the generation without
// locking either slot. A generation with no matching slot means no server.
struct ServerSlot {
	SRWLOCK lock = SRWLOCK_INIT;
	unsigned generation = 0;
	MainUiServerRecord server{};
};
ServerSlot slots[2]{};
constexpr MainUiServerRecord kNoServer{};
std::atomic_uint serverGeneration{0};

// Paint only. A failed queue submission keeps its generation unconsumed. Retry
// from the latest publication, never a retained row from an older connection.
unsigned consumedServer = ~0u;
DWORD retrySince = 0;
bool retryPending = false;
char lastRecorded[96]{};

template<class Copy>
bool TryReadServer(unsigned generation, Copy copy) {
	auto& slot = slots[generation & 1u];
	if (!TryAcquireSRWLockShared(&slot.lock)) return false;
	const bool current = generation == serverGeneration.load(std::memory_order_acquire);
	if (current) copy(slot.generation == generation ? slot.server : kNoServer);
	ReleaseSRWLockShared(&slot.lock);
	return current;
}

bool ShouldRemember(const char* address) {
	return address[0] && !ListenAddrIsLoopback(address) && !ListenAddrIsStrictLoopback(address)
		&& MainUiLayoutParamValid(900, address) && _stricmp(address, lastRecorded);
}
} // namespace

void MainUiServerSpawn(const char* address, const char* hostname, int port) {
	unsigned previous = serverGeneration.load(std::memory_order_acquire);
	MainUiServerRecord row{};
	if (address && address[0]) {
		if (port < 1 || port > 65535) port = 27015;
		if (strchr(address, ':')) strncpy_s(row.address, address, _TRUNCATE);
		else snprintf(row.address, sizeof(row.address), "%s:%d", address, port);
	}
	if (hostname) strncpy_s(row.name, hostname, _TRUNCATE);
	for (unsigned offset = 1; offset <= _countof(slots); ++offset) {
		const unsigned next = previous + offset;
		auto& slot = slots[next & 1u];
		if (!TryAcquireSRWLockExclusive(&slot.lock)) continue;
		slot.server = row;
		// A concurrent disconnect wins over a publication already in progress.
		if (serverGeneration.compare_exchange_strong(previous, next, std::memory_order_release))
			slot.generation = next;
		ReleaseSRWLockExclusive(&slot.lock);
		return;
	}
	// Never attribute a new session to the old server if neither slot was free.
	serverGeneration.fetch_add(1, std::memory_order_release);
}

void MainUiServerDisconnected() {
	consumedServer = serverGeneration.fetch_add(1, std::memory_order_release) + 1;
	lastRecorded[0] = 0;
	retryPending = false;
}

bool MainUiTryReadCurrentServer(MainUiServerRecord& out) {
	return TryReadServer(serverGeneration.load(std::memory_order_acquire),
		[&](const MainUiServerRecord& server) { out = server; });
}

void MainUiFillBattleServer(MainUiBattleRecord& battle) {
	TryReadServer(serverGeneration.load(std::memory_order_acquire), [&](const MainUiServerRecord& server) {
		strcpy_s(battle.server, server.address);
		strcpy_s(battle.serverName, server.name);
	});
}

void MainUiRememberServerTick(bool on, unsigned long now) {
	if (!on || !g_optMainUiRememberServers) {
		if (!on) lastRecorded[0] = 0;
		consumedServer = ~0u;
		retryPending = false;
		return;
	}
	if (!g_mainUiConnected) {
		lastRecorded[0] = 0;
		return;
	}
	if (!g_mainUiInGame || g_mainUiLoading) return;
	const unsigned generation = serverGeneration.load(std::memory_order_acquire);
	if (generation == consumedServer) return;
	if (retryPending && now - retrySince < 200u) return;

	retryPending = true;
	retrySince = now;
	MainUiServerRecord row{};
	if (!TryReadServer(generation, [&](const MainUiServerRecord& server) { row = server; })) return;
	if (ShouldRemember(row.address)) {
		strncpy_s(row.map, g_lastChapterMap, _TRUNCATE);
		if (!MainUiServicesRecent(row)) return;
		strcpy_s(lastRecorded, row.address);
	}
	consumedServer = generation;
	retryPending = false;
}
