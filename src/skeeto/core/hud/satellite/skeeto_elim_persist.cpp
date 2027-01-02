#include "hud/satellite/skeeto_elim_persist.h"
#include "platform/skeeto_game_paths.h"
#include "shared/skeeto_runtime.h"

#include <Windows.h>
#include <array>
#include <cerrno>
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
// The counter order is the v2 disk order. Only the first seven exist in v1.
constexpr std::atomic<int>* counters[] = {
	&g_elimSi, &g_elimCi, &g_elimSiMelee, &g_elimSkeet, &g_elimMeleeSkeet,
	&g_elimHs, &g_elimHsPool, &g_elimTank, &g_elimWitch
};
using Counts = std::array<int, _countof(counters)>;
std::atomic<bool> active{false}, dirty{false}, loadPending{false}, savePending{false};

// Capture the enable baseline once. A worker read publishes one immutable
// result. Only the game thread applies it to live counters after startup.
Counts atEnable{}, fromDisk{};
bool validFile = false;
std::atomic<bool> diskReady{false}, awaitingDisk{false};
// The game thread decides what the next HUD enable means.
enum class Resume { Load, Restore, Adopt };
Resume nextEnable = Resume::Load;
std::atomic<int> atClose[_countof(counters)]{};

// Only the game thread replaces the counter set. An odd or changed revision
// makes the worker defer a save instead of mixing two sets. Neither side waits.
std::atomic<unsigned> revision{0};
struct CounterTransition {
	CounterTransition() { revision.fetch_add(1, std::memory_order_acq_rel); }
	~CounterTransition() { revision.fetch_add(1, std::memory_order_release); }
};

bool ElimPersistFilePath(char (&out)[MAX_PATH], bool temp) {
	char dir[MAX_PATH]{};
	SkeetoGameRoot(dir, sizeof(dir));
	if (!dir[0]) return false;
	const int length = snprintf(out, sizeof(out), "%s\\skeeto_elim_stats.dat%s", dir, temp ? ".tmp" : "");
	return length > 0 && length < MAX_PATH;
}

int ElimPersistClamp(long long v) {
	if (v < 0) return 0;
	if (v > 2147483647LL) return 2147483647;
	return (int)v;
}

// Worker only. A temporarily inaccessible file must not be treated as empty.
bool ReadInitialCounts() {
	if (diskReady.load(std::memory_order_relaxed)) return true;
	char path[MAX_PATH]{};
	if (!ElimPersistFilePath(path, false)) return false;
	FILE* f = fopen(path, "r");
	if (!f && errno != ENOENT) return false;
	int version = 0;
	unsigned int seen = 0;
	long long v[9]{};
	char line[96]{};
	while (f && fgets(line, sizeof(line), f)) {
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
	if (f) {
		const bool readOk = !ferror(f);
		if (fclose(f) != 0 || !readOk) return false;
	}
	const bool v1 = version == 1 && seen == 0x7Fu;
	const bool v2 = version == 2 && seen == 0x1FFu;
	validFile = v1 || v2;
	if (validFile) {
		for (size_t i = 0; i < fromDisk.size(); ++i)
			fromDisk[i] = ElimPersistClamp(v[i]);
	}
	// Upgrade v1 or replace missing/malformed data at the next save boundary.
	if (!v2 && awaitingDisk.load(std::memory_order_acquire) && active.load(std::memory_order_acquire))
		dirty.store(true, std::memory_order_release);
	diskReady.store(true, std::memory_order_release);
	return true;
}

int WithInitialCount(size_t i, int current) {
	if (!validFile) return current;
	return ElimPersistClamp(static_cast<long long>(fromDisk[i]) + current - atEnable[i]);
}

bool SnapshotForSave(Counts& values) {
	const unsigned before = revision.load(std::memory_order_acquire);
	if (before & 1u) return false;
	const bool live = active.load(std::memory_order_acquire);
	const bool merge = awaitingDisk.load(std::memory_order_acquire);
	if (merge && !diskReady.load(std::memory_order_acquire)) return false;
	for (size_t i = 0; i < values.size(); ++i) {
		const int v = (live ? *counters[i] : atClose[i]).load(std::memory_order_acquire);
		values[i] = merge ? WithInitialCount(i, v) : v;
	}
	return before == revision.load(std::memory_order_acquire);
}

bool WriteCounts(const Counts& values) {
	char path[MAX_PATH]{}, temp[MAX_PATH]{};
	if (!ElimPersistFilePath(path, false) || !ElimPersistFilePath(temp, true)) return false;
	FILE* f = fopen(temp, "w");
	if (!f) return false;
	const int written = fprintf(f,
		"version=2\nsi=%d\nci=%d\nmelee=%d\nskeet=%d\nmelee_skeet=%d\nheadshots=%d\nheadshot_pool=%d\ntank=%d\nwitch=%d\n",
		values[0], values[1], values[2], values[3], values[4],
		values[5], values[6], values[7], values[8]);
	const bool streamOk = written > 0 && !ferror(f);
	const bool closeOk = fclose(f) == 0;
	if (!streamOk || !closeOk || !MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
		DeleteFileA(temp);
		return false;
	}
	return true;
}

void Deactivate() {
	if (!active.load(std::memory_order_relaxed)) return;
	// Later disconnects and chapter resets can erase the live HUD before the
	// worker pumps. The closing session keeps its own totals through that gap.
	{
		CounterTransition transition;
		for (size_t i = 0; i < _countof(counters); ++i)
			atClose[i].store(counters[i]->load(std::memory_order_relaxed), std::memory_order_release);
		active.store(false, std::memory_order_release);
	}
	if (dirty.load(std::memory_order_acquire))
		savePending.store(true, std::memory_order_release);
}

} // namespace

void ElimPersistStartup(bool enabled, int mode) {
	if (!enabled || mode != 3) return;
	nextEnable = Resume::Restore;
	active.store(true, std::memory_order_release);
	awaitingDisk.store(true, std::memory_order_release);
	if (ReadInitialCounts()) ElimPersistApplyLoaded();
}

void ElimPersistWorker(bool shutdown) {
	const bool load = loadPending.exchange(false, std::memory_order_acq_rel);
	const bool save = savePending.exchange(false, std::memory_order_acq_rel) || shutdown;
	if (!load && !save) return;
	if (awaitingDisk.load(std::memory_order_acquire)
		&& (active.load(std::memory_order_acquire) || dirty.load(std::memory_order_acquire))
		&& !ReadInitialCounts()) return;
	if (!save || !dirty.exchange(false, std::memory_order_acq_rel)) return;
	Counts values;
	if (!SnapshotForSave(values)) {
		dirty.store(true, std::memory_order_release);
		savePending.store(true, std::memory_order_release);
	} else if (!WriteCounts(values)) {
		dirty.store(true, std::memory_order_release);
	}
}

void ElimPersistApplyLoaded() {
	if (!awaitingDisk.load(std::memory_order_relaxed) || !active.load(std::memory_order_relaxed)
		|| !diskReady.load(std::memory_order_acquire)) return;
	CounterTransition transition;
	if (validFile) {
		for (size_t i = 0; i < _countof(counters); ++i) {
			const int current = counters[i]->load(std::memory_order_relaxed);
			// A concurrent event credit between the sample and the add must survive.
			const long long merged = WithInitialCount(i, current);
			counters[i]->fetch_add(static_cast<int>(merged - current), std::memory_order_release);
		}
	}
	awaitingDisk.store(false, std::memory_order_release);
}

void ElimPersistOnModeChange(int previous, int mode, bool enabled) {
	if (mode == 3) {
		// Selecting the mode adopts live counters. A disabled HUD can leave a
		// closing save in flight, so defer adoption until the HUD is enabled.
		nextEnable = Resume::Adopt;
		if (enabled) ElimPersistOnHudToggle(true, mode);
	} else if (previous == 3) {
		Deactivate();
	}
}

void ElimPersistOnHudToggle(bool enabled, int mode) {
	if (mode != 3) return;
	if (!enabled) {
		Deactivate();
		return;
	}
	{
		CounterTransition transition;
		if (nextEnable == Resume::Adopt) {
			awaitingDisk.store(false, std::memory_order_release);
		} else if (nextEnable == Resume::Restore) {
			for (size_t i = 0; i < _countof(counters); ++i)
				counters[i]->store(atClose[i].load(std::memory_order_relaxed), std::memory_order_release);
		} else {
			for (size_t i = 0; i < _countof(counters); ++i)
				atEnable[i] = counters[i]->load(std::memory_order_relaxed);
			awaitingDisk.store(true, std::memory_order_release);
		}
		nextEnable = Resume::Restore;
		active.store(true, std::memory_order_release);
	}
	if (awaitingDisk.load(std::memory_order_relaxed) && !diskReady.load(std::memory_order_acquire))
		loadPending.store(true, std::memory_order_release);
	else
		dirty.store(true, std::memory_order_release);
}

bool ElimPersistOnWorldBoundary(bool disconnected) {
	if (active.load(std::memory_order_acquire)) {
		savePending.store(true, std::memory_order_release);
	} else if (disconnected) {
		ElimResetCounts();
		return true;
	}
	return false;
}

void ElimPersistMarkChanged() {
	if (active.load(std::memory_order_relaxed))
		dirty.store(true, std::memory_order_release);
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
	{
		CounterTransition transition;
		// A manual reset supersedes an in-flight first load. A disconnected,
		// inactive HUD only resets the displayed counters, never the closed save.
		if (active.load(std::memory_order_relaxed))
			awaitingDisk.store(false, std::memory_order_release);
		for (auto* counter : counters)
			counter->store(0, std::memory_order_release);
	}
	ElimTankDedupClear();
	ElimPersistMarkChanged();
}
