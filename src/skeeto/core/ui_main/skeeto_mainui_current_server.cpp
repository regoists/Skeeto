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
SRWLOCK serverLock = SRWLOCK_INIT;
MainUiServerRecord currentServer{};
std::atomic_uint serverGeneration{0};

// Paint only. A failed queue submission keeps its generation unconsumed. Retry
// from the latest publication, never a retained row from an older connection.
unsigned consumedServer = ~0u;
DWORD retryServerAt = 0;
char lastRecorded[96]{};

template<class Copy>
bool TryReadServer(Copy copy) {
	if (!TryAcquireSRWLockShared(&serverLock)) return false;
	copy(currentServer);
	ReleaseSRWLockShared(&serverLock);
	return true;
}

bool ShouldRemember(const char* address) {
	return address[0] && !ListenAddrIsLoopback(address) && !ListenAddrIsStrictLoopback(address)
		&& MainUiLayoutParamValid(900, address) && _stricmp(address, lastRecorded);
}
} // namespace

void MainUiServerSpawn(const char* address, const char* hostname, int port) {
	MainUiServerRecord row{};
	if (address && address[0]) {
		if (port < 1 || port > 65535) port = 27015;
		if (strchr(address, ':')) strncpy_s(row.address, address, _TRUNCATE);
		else snprintf(row.address, sizeof(row.address), "%s:%d", address, port);
	}
	if (hostname) strncpy_s(row.name, hostname, _TRUNCATE);
	if (!TryAcquireSRWLockExclusive(&serverLock)) return;
	currentServer = row;
	serverGeneration.fetch_add(1, std::memory_order_release);
	ReleaseSRWLockExclusive(&serverLock);
}

void MainUiServerDisconnected() {
	if (!TryAcquireSRWLockExclusive(&serverLock)) return;
	currentServer = {};
	ReleaseSRWLockExclusive(&serverLock);
}

bool MainUiTryReadCurrentServer(MainUiServerRecord& out) {
	return TryReadServer([&](const MainUiServerRecord& server) { out = server; });
}

void MainUiFillBattleServer(MainUiBattleRecord& battle) {
	TryReadServer([&](const MainUiServerRecord& server) {
		strcpy_s(battle.server, server.address);
		strcpy_s(battle.serverName, server.name);
	});
}

void MainUiRememberServerTick(bool on, unsigned long now) {
	if (!on || !g_optMainUiRememberServers) {
		if (!on) lastRecorded[0] = 0;
		consumedServer = ~0u;
		retryServerAt = 0;
		return;
	}
	if (!g_mainUiConnected) {
		lastRecorded[0] = 0;
		return;
	}
	if (!g_mainUiInGame || g_mainUiLoading) return;
	if (serverGeneration.load(std::memory_order_acquire) == consumedServer) return;
	if (retryServerAt && (LONG)(now - retryServerAt) < 0) return;

	retryServerAt = now + 200u;
	unsigned generation;
	MainUiServerRecord row{};
	if (!TryReadServer([&](const MainUiServerRecord& server) {
		row = server;
		generation = serverGeneration.load(std::memory_order_acquire);
	})) return;
	if (ShouldRemember(row.address)) {
		strncpy_s(row.map, g_lastChapterMap, _TRUNCATE);
		if (!MainUiServicesRecent(row)) return;
		strcpy_s(lastRecorded, row.address);
	}
	consumedServer = generation;
	retryServerAt = 0;
}
