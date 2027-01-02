#include "hud/satellite/skeeto_elim_persist.h"
#include "shared/skeeto_runtime.h"

#include <Windows.h>
#include <cstdio>
#include <cstring>

std::atomic<int> g_elimSi{0};
std::atomic<int> g_elimCi{0};
std::atomic<int> g_elimSiMelee{0};
std::atomic<int> g_elimSkeet{0};
std::atomic<int> g_elimMeleeSkeet{0};
std::atomic<int> g_elimHs{0};
std::atomic<int> g_elimHsPool{0};
std::atomic<int> g_elimTank{0};
std::atomic<int> g_elimWitch{0};

namespace {
std::atomic<bool> g_elimPersistActive{false};
std::atomic<bool> g_elimPersistDirty{false};
std::atomic<bool> g_elimPersistLoadPending{false};
std::atomic<bool> g_elimPersistSavePending{false};
std::atomic<bool> g_elimPersistLoaded{false};

// =============================================================================
// Elim persist — kill-stats file, independent of Career Archive.
// Load once (acquire). Bad/missing file: mark dirty+loaded so next save rewrites.
// Never fopen on Paint. Worker save only after MarkChanged.
// =============================================================================
static void ElimPersistFilePath(char* out, size_t outN, bool temp) {
	if (!out || outN == 0) return;
	out[0] = 0;
	char dir[MAX_PATH]{};
	SkeetoGameRoot(dir, sizeof(dir));
	if (!dir[0]) return;
	snprintf(out, outN, "%s\\skeeto_elim_stats.dat%s", dir, temp ? ".tmp" : "");
	out[outN - 1] = 0;
}

static int ElimPersistClamp(long long v) {
	if (v < 0) return 0;
	if (v > 2147483647LL) return 2147483647;
	return (int)v;
}

void ElimPersistLoad() {
	if (!g_elimPersistActive.load(std::memory_order_acquire)
		|| g_elimPersistLoaded.load(std::memory_order_acquire)) return;
	char path[MAX_PATH]{};
	ElimPersistFilePath(path, sizeof(path), false);
	if (!path[0]) return;
	FILE* f = fopen(path, "r");
	if (!f) {
		g_elimPersistDirty.store(true, std::memory_order_release);
		g_elimPersistLoaded.store(true, std::memory_order_release);
		return;
	}
	int version = 0;
	unsigned int seen = 0;
	long long v[9]{};
	char line[96]{};
	while (fgets(line, sizeof(line), f)) {
		long long n = 0;
		if (sscanf(line, "version=%d", &version) == 1) continue;
		if (sscanf(line, "si=%lld", &n) == 1) { v[0] = n; seen |= 1u << 0; continue; }
		if (sscanf(line, "ci=%lld", &n) == 1) { v[1] = n; seen |= 1u << 1; continue; }
		if (sscanf(line, "melee=%lld", &n) == 1) { v[2] = n; seen |= 1u << 2; continue; }
		if (sscanf(line, "skeet=%lld", &n) == 1) { v[3] = n; seen |= 1u << 3; continue; }
		if (sscanf(line, "melee_skeet=%lld", &n) == 1) { v[4] = n; seen |= 1u << 4; continue; }
		if (sscanf(line, "headshots=%lld", &n) == 1) { v[5] = n; seen |= 1u << 5; continue; }
		if (sscanf(line, "headshot_pool=%lld", &n) == 1) { v[6] = n; seen |= 1u << 6; continue; }
		if (sscanf(line, "tank=%lld", &n) == 1) { v[7] = n; seen |= 1u << 7; continue; }
		if (sscanf(line, "witch=%lld", &n) == 1) { v[8] = n; seen |= 1u << 8; continue; }
	}
	fclose(f);
	// v1 files carry only the first seven counters: keep their values, leave tank/witch at
	// zero and mark dirty so the next save rewrites the file as v2.
	const bool v1Ok = version == 1 && seen == 0x7Fu;
	const bool v2Ok = version == 2 && seen == 0x1FFu;
	if (!v1Ok && !v2Ok) {
		g_elimPersistDirty.store(true, std::memory_order_release);
		g_elimPersistLoaded.store(true, std::memory_order_release);
		return;
	}
	if (v1Ok) g_elimPersistDirty.store(true, std::memory_order_release);
	g_elimSi.store(ElimPersistClamp(v[0]), std::memory_order_relaxed);
	g_elimCi.store(ElimPersistClamp(v[1]), std::memory_order_relaxed);
	g_elimSiMelee.store(ElimPersistClamp(v[2]), std::memory_order_relaxed);
	g_elimSkeet.store(ElimPersistClamp(v[3]), std::memory_order_relaxed);
	g_elimMeleeSkeet.store(ElimPersistClamp(v[4]), std::memory_order_relaxed);
	g_elimHs.store(ElimPersistClamp(v[5]), std::memory_order_relaxed);
	g_elimHsPool.store(ElimPersistClamp(v[6]), std::memory_order_relaxed);
	g_elimTank.store(ElimPersistClamp(v[7]), std::memory_order_relaxed);
	g_elimWitch.store(ElimPersistClamp(v[8]), std::memory_order_relaxed);
	g_elimPersistLoaded.store(true, std::memory_order_release);
}

// Worker-only. Event/Paint paths only set one atomic dirty flag; disk I/O is
// limited to existing map/session/process lifecycle boundaries.
void ElimPersistSaveWorker() {
	if (!g_elimPersistDirty.exchange(false, std::memory_order_acq_rel)) return;
	char path[MAX_PATH]{}, temp[MAX_PATH]{};
	ElimPersistFilePath(path, sizeof(path), false);
	ElimPersistFilePath(temp, sizeof(temp), true);
	if (!path[0] || !temp[0]) {
		g_elimPersistDirty.store(true, std::memory_order_release);
		return;
	}
	FILE* f = fopen(temp, "w");
	if (!f) {
		g_elimPersistDirty.store(true, std::memory_order_release);
		return;
	}
	fprintf(f,
		"version=2\nsi=%d\nci=%d\nmelee=%d\nskeet=%d\nmelee_skeet=%d\nheadshots=%d\nheadshot_pool=%d\ntank=%d\nwitch=%d\n",
		g_elimSi.load(std::memory_order_relaxed),
		g_elimCi.load(std::memory_order_relaxed),
		g_elimSiMelee.load(std::memory_order_relaxed),
		g_elimSkeet.load(std::memory_order_relaxed),
		g_elimMeleeSkeet.load(std::memory_order_relaxed),
		g_elimHs.load(std::memory_order_relaxed),
		g_elimHsPool.load(std::memory_order_relaxed),
		g_elimTank.load(std::memory_order_relaxed),
		g_elimWitch.load(std::memory_order_relaxed));
	const bool streamOk = !ferror(f);
	const bool closeOk = fclose(f) == 0;
	const bool writeOk = streamOk && closeOk;
	if (!writeOk || !MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
		DeleteFileA(temp);
		g_elimPersistDirty.store(true, std::memory_order_release);
	}
}

void ElimPersistDeactivate() {
	g_elimPersistLoadPending.store(false, std::memory_order_release);
	if (g_elimPersistActive.exchange(false, std::memory_order_acq_rel)
		&& g_elimPersistDirty.load(std::memory_order_acquire))
		g_elimPersistSavePending.store(true, std::memory_order_release);
}

} // namespace

void ElimPersistStartup(bool enabled, int mode) {
	g_elimPersistActive.store(enabled && mode == 3, std::memory_order_release);
	ElimPersistLoad();
}

void ElimPersistWorker(bool shutdown) {
	if (g_elimPersistLoadPending.exchange(false, std::memory_order_acq_rel))
		ElimPersistLoad();
	if (g_elimPersistSavePending.exchange(false, std::memory_order_acq_rel)
		|| (shutdown && g_elimPersistActive.load(std::memory_order_acquire)))
		ElimPersistSaveWorker();
}

void ElimPersistOnModeChange(int previous, int mode, bool enabled) {
	if (mode == 3) {
		// Explicitly selecting persistence adopts the current session counters.
		g_elimPersistLoaded.store(true, std::memory_order_release);
		g_elimPersistActive.store(enabled, std::memory_order_release);
		g_elimPersistDirty.store(enabled, std::memory_order_release);
	} else if (previous == 3) {
		ElimPersistDeactivate();
	}
}

void ElimPersistOnHudToggle(bool enabled, int mode) {
	if (mode != 3) return;
	if (!enabled) {
		ElimPersistDeactivate();
		return;
	}
	g_elimPersistActive.store(true, std::memory_order_release);
	if (!g_elimPersistLoaded.load(std::memory_order_acquire))
		g_elimPersistLoadPending.store(true, std::memory_order_release);
	else
		g_elimPersistDirty.store(true, std::memory_order_release);
}

bool ElimPersistOnWorldBoundary(bool disconnected) {
	if (g_elimPersistActive.load(std::memory_order_acquire)) {
		g_elimPersistSavePending.store(true, std::memory_order_release);
	} else if (disconnected) {
		ElimResetCounts();
		return true;
	}
	return false;
}

void ElimPersistMarkChanged() {
	if (g_elimPersistActive.load(std::memory_order_relaxed))
		g_elimPersistDirty.store(true, std::memory_order_release);
}

struct ElimTankDedupSlot {
	int uid = 0;
	DWORD at = 0;
};

static ElimTankDedupSlot g_elimTankDedup[4]{}; // overlapping multi-Tank deaths need more than one uid
static DWORD g_elimTankUnmatchedAt[2][4]{};    // id-less player_death / tank_killed pairing

static void ElimTankDedupClear() {
	memset(g_elimTankDedup, 0, sizeof(g_elimTankDedup));
	memset(g_elimTankUnmatchedAt, 0, sizeof(g_elimTankUnmatchedAt));
}

bool ElimTankEventIsDup(int uid, ElimTankSource event) {
	const DWORD now = GetTickCount();
	if (uid > 0) {
		int put = 0;
		for (int i = 0; i < 4; ++i) {
			if (g_elimTankDedup[i].at && now - g_elimTankDedup[i].at <= 3000u
				&& g_elimTankDedup[i].uid == uid)
				return true;
			if (!g_elimTankDedup[i].at || now - g_elimTankDedup[i].at > 3000u
				|| g_elimTankDedup[i].at < g_elimTankDedup[put].at)
				put = i;
		}
		g_elimTankDedup[put] = {uid, now};
		return false;
	}
	// Without an id, only pair opposite event sources. Repeated same-source events
	// can be distinct Tanks on multi-Tank servers and must each remain countable.
	const int source = event == ElimTankSource::TankKilled ? 1 : 0;
	const int other = source ^ 1;
	for (int i = 0; i < 4; ++i) {
		if (g_elimTankUnmatchedAt[other][i]
			&& now - g_elimTankUnmatchedAt[other][i] <= 3000u) {
			g_elimTankUnmatchedAt[other][i] = 0;
			return true;
		}
	}
	int put = 0;
	for (int i = 0; i < 4; ++i) {
		if (!g_elimTankUnmatchedAt[source][i]
			|| now - g_elimTankUnmatchedAt[source][i] > 3000u
			|| g_elimTankUnmatchedAt[source][i] < g_elimTankUnmatchedAt[source][put])
			put = i;
	}
	g_elimTankUnmatchedAt[source][put] = now;
	return false;
}

void ElimResetCounts() {
	g_elimSi.store(0, std::memory_order_relaxed);
	g_elimCi.store(0, std::memory_order_relaxed);
	g_elimSiMelee.store(0, std::memory_order_relaxed);
	g_elimSkeet.store(0, std::memory_order_relaxed);
	g_elimMeleeSkeet.store(0, std::memory_order_relaxed);
	g_elimHs.store(0, std::memory_order_relaxed);
	g_elimHsPool.store(0, std::memory_order_relaxed);
	g_elimTank.store(0, std::memory_order_relaxed);
	g_elimWitch.store(0, std::memory_order_relaxed);
	ElimTankDedupClear();
	ElimPersistMarkChanged();
}
