#include "hud/shared/skeeto_hud_finish.h"
#include <algorithm>
#include "settings/skeeto_hud_gate_settings.h"
#include "hud/satellite/skeeto_memory_hud.h"

#include "menu/shell/skeeto_menu_hud_preview.h"
#include "shared/skeeto_bounded_step.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_perf_guard_settings.h"
#include "hud/satellite/skeeto_instrument_skin.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "shared/skeeto_runtime.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_world_state.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/ui_ids/system.generated.h"

#include <Windows.h>
#include <Psapi.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cwchar>

static MemoryHudSettings memoryHud{};
const MemoryHudSettings& g_memoryHud = memoryHud;

void ClampMemoryHud() {
	memoryHud.align = std::clamp(memoryHud.align, 0, 3);
	ClampHudAbsCoord(memoryHud.absolute, &memoryHud.x, &memoryHud.y, 0, 600);
	HudClampFont(&memoryHud.font);
	memoryHud.scale = HudClampScale(memoryHud.scale);
	memoryHud.style = memoryHud.style ? 1 : 0;
}

static unsigned g_memoryHudLoadKeys = 0;

static void MemoryHudSettingsReset() {
	g_memoryHudLoadKeys = 0;
}

// One bit per current key, so a retired l4n_usage_hud_* line never overrides it.
template <unsigned Bit>
static void MemoryHudNoteCurrent() {
	g_memoryHudLoadKeys |= 1u << Bit;
}

static const SkeetoSettingsField kMemoryHudFields[] = {
	SkeetoField("memory_hud", memoryHud.enabled).OnSet(&MemoryHudNoteCurrent<0>),
	SkeetoField("memory_hud_abs", memoryHud.absolute).OnSet(&MemoryHudNoteCurrent<1>),
	SkeetoField("memory_hud_align", memoryHud.align).OnSet(&MemoryHudNoteCurrent<2>),
	SkeetoField("memory_hud_offset_x", memoryHud.x).OnSet(&MemoryHudNoteCurrent<3>),
	SkeetoField("memory_hud_offset_y", memoryHud.y).OnSet(&MemoryHudNoteCurrent<4>),
	SkeetoField("memory_hud_font", memoryHud.font).OnSet(&MemoryHudNoteCurrent<5>),
	SkeetoField("memory_hud_scale", memoryHud.scale).OnSet(&MemoryHudNoteCurrent<6>),
	SkeetoField("memory_hud_style", memoryHud.style).Flag().OnSet(&MemoryHudNoteCurrent<7>),
	SkeetoField("memory_hud_info", memoryHud.info).Flag(),
	SkeetoField("memory_hud_texture", memoryHud.texture),
};

// The retired prefix covered every row except info and texture.
static void MemoryHudLegacyLoad(const char* key, const char* value) {
	if (strncmp(key, "l4n_usage_hud", 13)) return;
	char current[64]{};
	const int n = snprintf(current, sizeof(current), "memory_hud%s", key + 13);
	if (n <= 0 || n >= (int)sizeof(current)) return;
	const int count = static_cast<int>(sizeof(kMemoryHudFields) / sizeof(kMemoryHudFields[0])) - 2;
	for (int i = 0; i < count; ++i) {
		if (strcmp(current, kMemoryHudFields[i].key) || (g_memoryHudLoadKeys & (1u << i))) continue;
		const unsigned seen = g_memoryHudLoadKeys;
		SkeetoSettingsFieldsLoad(&kMemoryHudFields[i], 1, current, value, true);
		g_memoryHudLoadKeys = seen; // retired lines stay last-wins among themselves
		return;
	}
}

static void MemoryHudClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	char key[48]{};
	const int count = static_cast<int>(sizeof(kMemoryHudFields) / sizeof(kMemoryHudFields[0])) - 2;
	for (int i = 0; i < count; ++i) {
		snprintf(key, sizeof(key), "l4n_usage_hud%s", kMemoryHudFields[i].key + 10);
		visit(ctx, key);
	}
}

struct MemoryHudSettingsReg {
	MemoryHudSettingsReg() {
		SkeetoSettingsRegisterFields("memory_hud", kMemoryHudFields, &MemoryHudLegacyLoad, &MemoryHudSettingsReset, true, &MemoryHudClaims);
	}
};
static MemoryHudSettingsReg g_memoryHudSettingsReg;

static SurfOwnedHudFont memoryHudFontSlot, memoryHudDetailFontSlot;
static DWORD g_memoryClearDcLastAt = 0;
static bool g_memoryClearDcHaveLast = false;
static std::atomic_bool g_memoryClearDcPending{false};
static std::atomic_bool g_memoryClearDcManual{false};
static bool g_memoryDcClearing = false;
static DWORD g_memoryHudSampleAt = 0;
static unsigned int g_memoryDcBytes = 0;
static unsigned int g_memoryDcLimitBytes = 0;
static unsigned int g_memoryDcLockedBytes = 0;
static unsigned int g_memoryLastReleasedBytes = 0;
static unsigned long long g_memoryWorkingSetBytes = 0, g_memoryPrivateBytes = 0;
static bool g_memoryHaveProcess = false;
static std::atomic_bool g_memoryFreeScanWanted{false}, g_memoryFreeScanValid{false};
static std::atomic<unsigned long long> g_memoryLargestFreeBytes{0};
static std::atomic<unsigned> g_memoryFreeScanGeneration{1}, g_memoryFreeSnapshotGeneration{0};
static unsigned long long g_memoryAvailBytes = 0;
static int g_memoryEnts = 0;
static bool g_memoryHudHaveSample = false;
static bool g_memoryHaveDc = false, g_memoryHaveAv = false, g_memoryHaveEnts = false;
// Paint-owned. Missing/unsupported cache does not suppress Windows AV or ENTS.
static int g_memoryBridgeState = 0; // 0=not resolved, 1=cache ready, 2=unavailable
static HMODULE g_memoryDcModule = nullptr;
static void* g_memoryDataCache = nullptr;
static bool g_memoryDcFaulted = false;

void MemoryHudNudgeScreen(int dx, int dy) {
	HudNudgeAbs(&memoryHud.absolute, &memoryHud.x, &memoryHud.y,
		memoryHud.align, dx, dy);
}

// These are the L4D2 VDataCache003 layouts, not Source SDK 2013 IAppSystem slots.
// Verified in game 2.2.4.3 datacache.dll: GetStatus=8, Flush=13, both ret 8.
struct MemoryCacheStatus { unsigned bytes, items, lockedBytes, lockedItems, finds, hits; };
struct MemoryCacheLimits { unsigned maxBytes, maxItems, minBytes, minItems; };
static_assert(sizeof(MemoryCacheStatus) == 24 && sizeof(MemoryCacheLimits) == 16, "datacache ABI");

static void* MemoryHudMethod(void* object, int slot, HMODULE module) {
	if (!object || !module) return nullptr;
	__try {
		if (!IfaceAlive(object)) return nullptr;
		void* fn = VGet(object, slot);
		HMODULE owner = nullptr;
		if (!fn || !IsExec(fn) || !GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
			| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<LPCSTR>(fn), &owner) || owner != module) return nullptr;
		return fn;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

static bool MemoryHudResolveDc() {
	const HMODULE mod = GetModuleHandleA("datacache.dll");
	if (mod != g_memoryDcModule) {
		g_memoryDcModule = mod;
		g_memoryDataCache = nullptr;
		g_memoryDcFaulted = false;
		g_memoryBridgeState = 0;
	}
	if (!mod || g_memoryDcFaulted) return false;
	if (g_memoryDataCache) return true;
	__try {
		void* object = GetIface("datacache.dll", "VDataCache003");
		const auto status = static_cast<const unsigned char*>(MemoryHudMethod(object, 8, mod));
		const auto flush = static_cast<const unsigned char*>(MemoryHudMethod(object, 13, mod));
		// Guard the verified ABI before passing writable status buffers or purge args.
		static const unsigned char statusPrefix[] = {0x55,0x8B,0xEC,0x8B,0x45,0x08,0x33,0xD2,0x56};
		static const unsigned char flushPrefix[] = {0x55,0x8B,0xEC,0x56,0x8B,0xF1,0x80,0xBE,0x88,0,0,0,0};
		if (!status || !flush || memcmp(status, statusPrefix, sizeof(statusPrefix))
			|| memcmp(flush, flushPrefix, sizeof(flushPrefix))) {
			g_memoryBridgeState = 2;
			g_memoryDcFaulted = true;
			return false;
		}
		g_memoryDataCache = object;
		g_memoryBridgeState = 1;
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_memoryBridgeState = 2;
		g_memoryDcFaulted = true;
		return false;
	}
}

bool MemoryHudReadDc(unsigned* used, unsigned* limit) {
	if (g_memoryDcClearing || !MemoryHudResolveDc()) return false;
	__try {
		using Fn = void(__thiscall*)(void*, MemoryCacheStatus*, MemoryCacheLimits*);
		auto fn = reinterpret_cast<Fn>(MemoryHudMethod(g_memoryDataCache, 8, g_memoryDcModule));
		if (!fn) return false;
		MemoryCacheStatus status{};
		MemoryCacheLimits limits{};
		fn(g_memoryDataCache, &status, &limits);
		if (limits.maxBytes < 16u * 1024u * 1024u || limits.maxBytes == 0xFFFFFFFFu
			) return false;
		g_memoryDcLockedBytes = status.lockedBytes > status.bytes ? status.bytes : status.lockedBytes;
		*used = status.bytes;
		*limit = limits.maxBytes;
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_memoryDcFaulted = true;
		g_memoryBridgeState = 2;
		return false;
	}
}

static bool MemoryHudReadEnts(int* count) {
	const HMODULE mod = GetModuleHandleA("client.dll");
	__try {
		// VClientEntityList003::NumberOfEntities(true), slot 5, ret 4.
		using Fn = int(__thiscall*)(void*, bool);
		auto fn = reinterpret_cast<Fn>(MemoryHudMethod(g_entlist, 5, mod));
		if (!fn) return false;
		static const unsigned char prefix[] = {0x55,0x8B,0xEC,0x80,0x7D,0x08,0x01};
		if (memcmp(reinterpret_cast<const void*>(fn), prefix, sizeof(prefix))) return false;
		const int value = fn(g_entlist, true);
		if (value < 0 || value > 65536) return false;
		*count = value;
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void MemoryHudSetScanWanted(bool wanted) {
	// Only the game/Paint thread changes the requested lifecycle.
	if (g_memoryFreeScanWanted.load(std::memory_order_relaxed) != wanted) {
		g_memoryFreeScanGeneration.fetch_add(1, std::memory_order_acq_rel);
		g_memoryFreeScanWanted.store(wanted, std::memory_order_release);
		g_memoryFreeScanValid.store(false, std::memory_order_release);
	}
	if (!wanted) g_memoryFreeScanValid.store(false, std::memory_order_release);
}

static bool MemoryHudHaveFreeSnapshot() {
	return g_memoryFreeScanWanted.load(std::memory_order_acquire)
		&& g_memoryFreeScanValid.load(std::memory_order_acquire)
		&& g_memoryFreeSnapshotGeneration.load(std::memory_order_acquire)
			== g_memoryFreeScanGeneration.load(std::memory_order_acquire);
}

static void MemoryHudClearSample() {
	MemoryHudSetScanWanted(false);
	g_memoryHudHaveSample = false;
	g_memoryHaveDc = g_memoryHaveAv = g_memoryHaveEnts = false;
	g_memoryHaveProcess = false;
	g_memoryHudSampleAt = 0;
	g_memoryDcBytes = g_memoryDcLimitBytes = 0;
	g_memoryDcLockedBytes = 0;
	g_memoryAvailBytes = 0;
	g_memoryEnts = 0;
}

static bool MemoryHudPressure(unsigned used, unsigned limit, unsigned long long avail) {
	return avail < 300ull * 1048576ull
		|| (limit != 0 && 10ull * used >= 9ull * limit);
}

void MemoryHudWorkerPump() {
	// Existing worker only: Windows queries, no game interfaces or entity access.
	static bool active = false, haveCompleted = false;
	static DWORD completedAt = 0;
	static unsigned generation = 0;
	static unsigned long long cursor = 0, ceiling = 0, largest = 0;
	const unsigned requested = g_memoryFreeScanGeneration.load(std::memory_order_acquire);
	if (requested != generation) {
		generation = requested;
		active = haveCompleted = false;
		g_memoryFreeScanValid.store(false, std::memory_order_release);
	}
	if (!g_memoryFreeScanWanted.load(std::memory_order_acquire)) {
		active = haveCompleted = false;
		g_memoryFreeScanValid.store(false, std::memory_order_release);
		return;
	}
	const DWORD started = GetTickCount();
	if (!active) {
		if (haveCompleted && started - completedAt < 30000u) return;
		SYSTEM_INFO info{};
		GetSystemInfo(&info);
		ceiling = reinterpret_cast<uintptr_t>(info.lpMaximumApplicationAddress);
		cursor = largest = 0;
		active = true;
	}
	for (int i = 0; i < 64; ++i) {
		if (!g_memoryFreeScanWanted.load(std::memory_order_acquire)
			|| g_memoryFreeScanGeneration.load(std::memory_order_acquire) != generation) {
			active = haveCompleted = false;
			return;
		}
		MEMORY_BASIC_INFORMATION region{};
		const SIZE_T read = VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(cursor)),
			&region, sizeof(region));
		const unsigned long long next = reinterpret_cast<uintptr_t>(region.BaseAddress)
			+ static_cast<unsigned long long>(region.RegionSize);
		if (read != sizeof(region) || region.RegionSize == 0 || next <= cursor) {
			active = false;
			haveCompleted = true;
			completedAt = GetTickCount();
			g_memoryFreeScanValid.store(false, std::memory_order_release);
			return;
		}
		if (region.State == MEM_FREE && region.RegionSize > largest) largest = region.RegionSize;
		cursor = next;
		if (cursor > ceiling) {
			active = false;
			haveCompleted = true;
			completedAt = GetTickCount();
			if (g_memoryFreeScanWanted.load(std::memory_order_acquire)
				&& g_memoryFreeScanGeneration.load(std::memory_order_acquire) == generation) {
				g_memoryLargestFreeBytes.store(largest, std::memory_order_relaxed);
				g_memoryFreeSnapshotGeneration.store(generation, std::memory_order_release);
				g_memoryFreeScanValid.store(true, std::memory_order_release);
			}
			return;
		}
		if (GetTickCount() - started >= 2u) return;
	}
}

static void MemoryHudSample() {
	if (g_memoryDcClearing) return;
	const DWORD now = GetTickCount();
	if (g_memoryHudSampleAt && now - g_memoryHudSampleAt < 1000u) return;
	g_memoryHudSampleAt = now;
	g_memoryHaveDc = MemoryHudReadDc(&g_memoryDcBytes, &g_memoryDcLimitBytes);
	MEMORYSTATUSEX mem{};
	mem.dwLength = sizeof(mem);
	g_memoryHaveAv = GlobalMemoryStatusEx(&mem) != FALSE;
	if (g_memoryHaveAv) g_memoryAvailBytes = mem.ullAvailVirtual;
	g_memoryHaveEnts = memoryHud.enabled && MemoryHudReadEnts(&g_memoryEnts);
	g_memoryHaveProcess = false;
	if (memoryHud.enabled && memoryHud.info) {
		PROCESS_MEMORY_COUNTERS_EX process{};
		process.cb = sizeof(process);
		g_memoryHaveProcess = GetProcessMemoryInfo(GetCurrentProcess(),
			reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&process), sizeof(process)) != FALSE;
		if (g_memoryHaveProcess) {
			g_memoryWorkingSetBytes = process.WorkingSetSize;
			g_memoryPrivateBytes = process.PrivateUsage;
		}
	}
	g_memoryHudHaveSample = g_memoryHaveDc || g_memoryHaveAv || g_memoryHaveEnts;
	if (g_optClientAutoClearDatacache && g_memoryHaveDc && g_memoryHaveAv
		&& (!g_memoryClearDcHaveLast || now - g_memoryClearDcLastAt >= 600000u)
		&& MemoryHudPressure(g_memoryDcBytes, g_memoryDcLimitBytes, g_memoryAvailBytes))
		g_memoryClearDcPending.store(true, std::memory_order_release);
}

void MemoryHudCompact(wchar_t (&out)[96]) {
	wchar_t dc[32] = L"--", av[32] = L"--";
	if (g_memoryHaveDc) swprintf_s(dc,L"%u/%u",g_memoryDcBytes >> 20,g_memoryDcLimitBytes >> 20);
	if (g_memoryHaveAv) swprintf_s(av,L"%llu",static_cast<unsigned long long>(g_memoryAvailBytes >> 20));
	swprintf_s(out,L"DC  %s    AV  %s MB",dc,av);
}

void MemoryHudTick() {
	if (!memoryHud.enabled && !HudSuitePartEnabled(HudPartMemory) && !g_optClientAutoClearDatacache
		&& !g_memoryClearDcManual.load(std::memory_order_acquire)
		&& !g_memoryHudHaveSample && !g_memoryHudSampleAt) {
		MemoryHudSetScanWanted(false);
		return;
	}
	const bool valid = SkeetoFeaturesOn() && g_engine && EngInGame() && !EngDrawingLoading();
	const bool detailed = valid && memoryHud.enabled && memoryHud.info;
	MemoryHudSetScanWanted(detailed);
	if (!valid || (!memoryHud.enabled && !HudSuitePartEnabled(HudPartMemory) && !g_optClientAutoClearDatacache)) {
		g_memoryClearDcPending.store(false, std::memory_order_release);
		if (!valid && g_memoryClearDcManual.exchange(false, std::memory_order_acq_rel))
			ConEcho("datacache: unavailable while disconnected, loading or Skeeto is disabled");
		if (g_memoryHudHaveSample || g_memoryHudSampleAt) MemoryHudClearSample();
		return;
	}
	MemoryHudSample();
}

static bool MemoryHudFlushDc(unsigned* released) {
	if (!MemoryHudResolveDc()) return false;
	__try {
		using Fn = unsigned(__thiscall*)(void*, bool, bool);
		auto fn = reinterpret_cast<Fn>(MemoryHudMethod(g_memoryDataCache, 13, g_memoryDcModule));
		if (!fn) return false;
		// Never force eviction of locked resources. Engine notifications remain enabled.
		*released = fn(g_memoryDataCache, true, true);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		g_memoryDcFaulted = true;
		g_memoryBridgeState = 2;
		return false;
	}
}

void MemoryDatacachePump() {
	if (g_memoryDcClearing) return;
	const bool manual = g_memoryClearDcManual.exchange(false, std::memory_order_acq_rel);
	const bool automatic = g_memoryClearDcPending.exchange(false, std::memory_order_acq_rel)
		&& g_optClientAutoClearDatacache;
	if (!manual && !automatic) return;
	if (!SkeetoFeaturesOn() || !g_engine || !EngInGame() || EngDrawingLoading()
		|| g_hudPostMissionQuiet) {
		if (manual) ConEcho("datacache: unavailable while disconnected, loading or Skeeto is disabled");
		return;
	}
	const DWORD now = GetTickCount();
	if (g_memoryClearDcHaveLast && now - g_memoryClearDcLastAt < (manual ? 5000u : 600000u)) {
		if (manual) ConEcho("datacache: please wait at least 5 seconds between manual clears");
		return;
	}
	unsigned used = 0, limit = 0;
	if (!MemoryHudReadDc(&used, &limit)) {
		if (manual) ConEcho("datacache: game interface unavailable; no cleanup performed");
		return;
	}
	if (!manual) {
		MEMORYSTATUSEX mem{};
		mem.dwLength = sizeof(mem);
		if (!GlobalMemoryStatusEx(&mem) || !MemoryHudPressure(used, limit, mem.ullAvailVirtual)) return;
	}
	g_memoryDcClearing = true;
	unsigned released = 0;
	const bool ok = MemoryHudFlushDc(&released);
	g_memoryDcClearing = false;
	g_memoryClearDcPending.store(false, std::memory_order_release);
	if (!ok) {
		if (manual) ConEcho("datacache: cleanup failed; no forced eviction attempted");
		return;
	}
	g_memoryLastReleasedBytes = released;
	g_memoryClearDcLastAt = GetTickCount();
	g_memoryClearDcHaveLast = true;
	g_memoryHudSampleAt = 0;
	if (manual) {
		char message[128];
		snprintf(message, sizeof(message), "datacache: released %.1f MB of unlocked cache", released / 1048576.0);
		ConEcho(message);
	}
	Log("datacache: cleared unlocked cache, released=%u manual=%d", released, manual ? 1 : 0);
}

void MemoryHudCmdClearDatacache(int*) {
	// Command callbacks only enqueue; the game/Paint thread owns the cache operation.
	g_memoryClearDcManual.store(true, std::memory_order_release);
}

static COLORREF MemoryHudRatioColor(float value, float warn, float danger,
	bool highIsBad, COLORREF safeColor) {
	const bool bad = highIsBad ? value >= danger : value <= danger;
	const bool mid = highIsBad ? value >= warn : value <= warn;
	if (bad) return RGB(255, 86, 72);
	if (mid) return RGB(248, 194, 88);
	return safeColor;
}

struct MemoryHudRow {
	const wchar_t* label;
	wchar_t value[128];
	COLORREF base, color;
	const wchar_t* secondLabel;
	wchar_t secondValue[64];
	float load = -1.f;
};

static int MemoryHudBuildRows(MemoryHudRow (&rows)[7], bool preview) {
	const bool fake = preview && !memoryHud.enabled;
	const bool haveDc = g_memoryHaveDc || fake, haveAv = g_memoryHaveAv || fake;
	const bool haveEnts = g_memoryHaveEnts || fake;
	const unsigned dc = g_memoryHaveDc ? g_memoryDcBytes : 124u * 1048576u;
	const unsigned limit = g_memoryHaveDc ? g_memoryDcLimitBytes : 2048u * 1048576u;
	const double avMb = g_memoryHaveAv ? g_memoryAvailBytes / 1048576.0 : 512.0;
	const int ents = g_memoryHaveEnts ? g_memoryEnts : 901;
	const COLORREF muted = RGB(170, 180, 184);
	rows[0].label = L"DC"; rows[0].base = RGB(92, 206, 244);
	rows[1].label = L"AV"; rows[1].base = RGB(123, 218, 159);
	rows[2].label = L"ENTS"; rows[2].base = RGB(190, 166, 242);
	for (int i = 0; i < 7; ++i) rows[i].color = muted;
	if (haveDc) {
		swprintf_s(rows[0].value, L"%.0f/%.0f MB", dc / 1048576.0, limit / 1048576.0);
		if (limit) rows[0].load = float(dc) / limit;
		rows[0].color = MemoryHudRatioColor(rows[0].load,
			0.70f, 0.90f, true, rows[0].base);
	} else wcsncpy_s(rows[0].value, g_memoryBridgeState == 2
		? UiText(UiId::Text_aadd0ea4, L"N/A") : UiText(UiId::Text_c57f260f, L"WAIT"), _TRUNCATE);
	if (haveAv) {
		swprintf_s(rows[1].value, L"%.0f MB", avMb);
		rows[1].color = MemoryHudRatioColor(float(avMb), 512.f, 256.f, false, rows[1].base);
	} else wcscpy_s(rows[1].value, L"--");
	if (haveEnts) {
		swprintf_s(rows[2].value, L"%d", ents);
		rows[2].color = MemoryHudRatioColor(float(ents), 1500.f, 1850.f, true, rows[2].base);
	} else wcscpy_s(rows[2].value, L"--");
	if (!memoryHud.info) return 3;
	rows[5] = rows[2];
	rows[2] = rows[1];
	rows[1].label = UiText(UiId::MemoryCacheLocked, L"锁定");
	rows[1].base = RGB(128, 191, 214);
	rows[1].secondLabel = UiText(UiId::MemoryCacheUnlocked, L"未锁定");
	wcscpy_s(rows[1].secondValue, L"--");
	rows[3].label = UiText(UiId::MemoryLargestFree, L"最大连续内存");
	rows[3].base = RGB(148, 204, 169);
	rows[4].label = UiText(UiId::MemoryProcessPair, L"实际占用");
	rows[4].base = RGB(255, 255, 255);
	rows[4].secondLabel = UiText(UiId::MemoryPrivateCommit, L"私有提交");
	wcscpy_s(rows[4].secondValue, L"--");
	rows[6].label = UiText(UiId::MemoryLastClear, L"CLR");
	rows[6].base = RGB(157, 177, 194);
	wcscpy_s(rows[1].value, L"--");
	wcscpy_s(rows[3].value, L"--");
	wcscpy_s(rows[4].value, L"--");
	if (haveDc) {
		const unsigned locked = fake ? 32u * 1048576u : g_memoryDcLockedBytes;
		const unsigned unlocked = dc > locked ? dc - locked : 0;
		swprintf_s(rows[1].value, L"%.0f MB", locked / 1048576.0);
		swprintf_s(rows[1].secondValue, L"%.0f MB", unlocked / 1048576.0);
		rows[1].color = rows[1].base;
	}
	if (MemoryHudHaveFreeSnapshot() || fake) {
		const double largest = fake ? 256.0 : g_memoryLargestFreeBytes.load(std::memory_order_relaxed) / 1048576.0;
		swprintf_s(rows[3].value, L"%.0f MB", largest);
		rows[3].color = MemoryHudRatioColor(float(largest), 256.f, 128.f, false, rows[3].base);
	}
	if (g_memoryHaveProcess || fake) {
		const double ram = fake ? 850.0 : g_memoryWorkingSetBytes / 1048576.0;
		const double commit = fake ? 1100.0 : g_memoryPrivateBytes / 1048576.0;
		swprintf_s(rows[4].value, L"%.0f MB", ram);
		swprintf_s(rows[4].secondValue, L"%.0f MB", commit);
		rows[4].color = rows[4].base;
	}
	if (g_memoryClearDcHaveLast || fake) {
		const double released = fake ? 96.0 : g_memoryLastReleasedBytes / 1048576.0;
		const unsigned seconds = fake ? 45 : (GetTickCount() - g_memoryClearDcLastAt) / 1000u;
		swprintf_s(rows[6].value, UiText(UiId::MemoryClearHistory, L"%.0f MB / %us"), released, seconds);
		rows[6].color = rows[6].base;
	} else wcsncpy_s(rows[6].value, UiText(UiId::MemoryNeverCleared, L"--"), _TRUNCATE);
	return 7;
}

// Fixed, bounded line mapping; labels stay next to their values in both styles.
static void MemoryHudPaintLayout(int sw, int sh, bool preview, bool compact) {
	const int sc = memoryHud.scale;
	const int mainPx = HudScalePx(memoryHud.font, sc);
	const unsigned long font = HudAcquireLayoutFont(mainPx, memoryHudFontSlot, 700);
	if (!font) return;
	MemoryHudRow rows[7]{};
	const int count = MemoryHudBuildRows(rows, preview);
	const bool detailed = count == 7;
	// Keep the address-space and entity readouts together in both modes.
	// Secondary diagnostics sit below this pair and never displace it.
	const int detailPx = (std::min)(mainPx, HudScalePx(HudSmLayoutBase(memoryHud.font), sc));
	const auto detail = HudAcquireLayoutFont(detailPx, memoryHudDetailFontSlot, 600);
	if (!detail) return;
	const int mainH = memoryHudFontSlot.linePx, smallH = memoryHudDetailFontSlot.linePx;
	const int pad = HudScalePx(8, sc), gap = SurfTextWFont(detail, L" ");
	const int gutter = pad * 2;
	const int rowH = smallH + HudScalePx(compact ? 2 : 4, sc);
	const int titleH = compact ? 0 : mainH + pad;
	const int meterH = HudScalePx(compact ? 4 : 6, sc);
	const int meterGap = meterH + HudScalePx(6, sc);
	const int digitH = (std::max)(mainH, mainPx + HudScalePx(3, sc));
	const int readH = (std::max)(digitH, smallH) + pad;
	const int av = detailed ? 2 : 1, ents = detailed ? 5 : 2;
	const int unitW = SurfTextWFont(detail, L"MB");
	auto fieldWidth = [&](const wchar_t* label, const wchar_t* value) {
		return SurfTextWFont(detail, label) + gap + SurfTextWFont(detail, value);
	};
	const int dcW = fieldWidth(rows[0].label, rows[0].value);
	const int clearW = detailed ? fieldWidth(rows[6].label, rows[6].value) : 0;
	const auto* title = UiText(UiId::MemoryHudCardTitle, L"MEMORY");
	const auto* brand = UiText(UiId::MemoryHudBrand, L"Skeeto");
	const int chipW = compact ? 0 : mainH + gap;
	const int titleW = compact ? 0 : chipW + SurfTextWFont(font, title) + gutter + SurfTextWFont(detail, brand);
	int inner = (std::max)(titleW, dcW + (detailed ? gutter + clearW : 0));
	// Strip only the fixed MB suffix in this local copy, before measuring.
	wchar_t* suffix = wcschr(rows[av].value, L' ');
	if (suffix) *suffix = 0;
	const int gaugeW = (std::max)(skfinish::DigitsWidth(digitH, L"0000"), SurfTextWFont(font, L"8888"));
	const int entDigits = (std::max)({gaugeW, skfinish::DigitsWidth(digitH, rows[ents].value),
		SurfTextWFont(font, rows[ents].value)});
	const int availableW = SurfTextWFont(detail, rows[av].label) + gap * 2 + gaugeW + unitW;
	const int entitiesW = SurfTextWFont(detail, rows[ents].label) + gap + entDigits;
	inner = (std::max)(inner, availableW + gutter + entitiesW);
	if (detailed) {
		for (int i : {1, 3, 4}) {
			const auto& r = rows[i];
			const int extra = r.secondLabel ? gutter + fieldWidth(r.secondLabel, r.secondValue) : 0;
			inner = (std::max)(inner, fieldWidth(r.label, r.value) + extra);
		}
	}
	const int panelW = pad * 2 + inner;
	const int panelH = pad * 2 + titleH + rowH + meterGap + readH + (detailed ? 3 * rowH : 0);
	int x = 0, y = 0;
	HudFinalizePos(&memoryHud.absolute, &memoryHud.x, &memoryHud.y,
		memoryHud.align, sw, sh, panelW, panelH, &x, &y);
	const COLORREF accent = rows[0].color;
	const COLORREF labelColor = RGB(201, 217, 228), white = RGB(237, 244, 249);
	const int tx = x + pad, end = tx + inner;
	SurfColor(7, 14, 22, 74);
	SurfFill(x, y, x + panelW, y + panelH);
	skfinish::Wash(x, y, panelW, panelH, RGB(12, 28, 40), compact ? 38 : 50);
	int ty = y + pad;
	if (!compact) {
		// Three banks form a small RAM silhouette beside the title.
		const int unit = mainH / 5;
		for (int i = 0; i < 3; ++i) {
			const int top = ty + (1 + i * 3) * mainH / 10;
			SurfColor(GetRValue(accent), GetGValue(accent), GetBValue(accent), 234);
			SurfFill(tx, top, tx + mainH, top + unit);
			SurfColor(9, 18, 27, 192);
			SurfFill(tx + unit, top, tx + unit + 1, top + unit);
		}
		SurfTextAt(font, tx + chipW, ty, white, title);
		SurfTextAt(detail, end - SurfTextWFont(detail, brand), ty + (mainH - smallH) / 2, labelColor, brand);
		ty += titleH;
	}
	auto field = [&](int at, const wchar_t* name, const wchar_t* value, COLORREF color, bool stretch) {
		SurfTextAt(detail, at, ty, labelColor, name);
		const int valueX = stretch ? end - SurfTextWFont(detail, value) : at + SurfTextWFont(detail, name) + gap;
		SurfTextAt(detail, valueX, ty, color, value);
	};
	field(tx, rows[0].label, rows[0].value, accent, !detailed);
	if (detailed) field(end - clearW, rows[6].label, rows[6].value, rows[6].color, false);
	ty += rowH;
	if (rows[0].load >= 0.f) {
		skfinish::Meter(tx, ty, inner, meterH, rows[0].load, accent);
		const int notch = HudScalePx(2, sc);
		// Ten banks track capacity. The longer cuts mark actual pressure thresholds.
		for (int i = 1; i < 10; ++i) {
			const int tick = tx + inner * i / 10;
			SurfColor(8, 16, 21, 225);
			SurfFill(tick, ty, tick + notch, ty + meterH);
			if (i == 7 || i == 9) {
				SurfColor(255, i == 7 ? 192 : 93, 73, 245);
				SurfFill(tick, ty + meterH, tick + notch, ty + meterH + notch);
			}
		}
	}
	ty += meterGap;
	const int cy = ty + readH / 2;
	auto read = [&](int at, int right, const MemoryHudRow& r) {
		SurfTextAt(detail, at, cy - smallH / 2, labelColor, r.label);
		const int digits = skfinish::DigitsWidth(digitH, r.value);
		if (!skfinish::Digits(right - digits, cy - digitH / 2, digitH, r.color, r.value))
			SurfTextAt(font, right - SurfTextWFont(font, r.value), cy - mainH / 2, r.color, r.value);
	};
	read(tx, tx + availableW - unitW - gap, rows[av]);
	if (suffix) SurfTextAt(detail, tx + availableW - unitW, cy - smallH / 2, labelColor, L"MB");
	read(end - entitiesW, end, rows[ents]);
	ty += readH;
	if (detailed) {
		for (int i : {1, 3, 4}) {
			const auto& r = rows[i];
			field(tx, r.label, r.value, i == 3 ? r.color : white, !r.secondLabel);
			if (r.secondLabel)
				field(end - fieldWidth(r.secondLabel, r.secondValue), r.secondLabel, r.secondValue, white, false);
			ty += rowH;
		}
	}
}

static bool MemoryHudPaintTexture(int sw, int sh, bool preview) {
	using namespace instrument;
	const int sc = memoryHud.scale;
	const int fontPx = HudScalePx(memoryHud.font, sc);
	const int detailPx = HudScalePx(HudSmLayoutBase(memoryHud.font), sc);
	const auto font = HudAcquireLayoutFont(fontPx, memoryHudFontSlot, 700);
	const auto detail = HudAcquireLayoutFont(detailPx, memoryHudDetailFontSlot, 600);
	if (!font || !detail) return false;

	MemoryHudRow rows[7]{};
	const bool full = MemoryHudBuildRows(rows, preview) == 7;
	struct Cell {
		Area area;
		const wchar_t *label, *value;
		unsigned long font;
		int height, valueWidth;
		COLORREF color;
	};
	Cell cells[9]{};
	int count = 0;
	Size size{HudScalePx(full ? 360 : 288, sc), HudScalePx(full ? 158 : 79, sc)};
	auto add = [&](int row, int column, const wchar_t* label, const wchar_t* value, COLORREF color) {
		const Area area = MemoryMetric(full, row, column);
		const auto f = row == 0 ? font : detail;
		const int h = row == 0 ? fontPx : detailPx;
		const int valueWidth = SurfTextWFont(f, value);
		size = Fit(size, area, SurfTextWFont(f, label) + HudScalePx(7, sc) + valueWidth, h);
		cells[count++] = {area, label, value, f, h, valueWidth, color};
	};
	auto metric = [&](int row, int column, int i) {
		const auto& m = rows[i];
		const bool alert = m.color == RGB(255, 86, 72) || m.color == RGB(248, 194, 88);
		const COLORREF color = alert ? m.color : (row < 2 ? RGB(245, 247, 249) : RGB(212, 218, 224));
		add(row, column, m.label, m.value, color);
	};

	// Remaining address space is the primary readout; cache and entity count are secondary.
	metric(0, 0, full ? 2 : 1);
	metric(1, 1, 0);
	metric(1, 2, full ? 5 : 2);
	if (full) {
		const COLORREF quiet = RGB(212, 218, 224);
		metric(2, 1, 1);
		add(2, 2, rows[1].secondLabel, rows[1].secondValue, quiet);
		metric(3, 0, 3);
		metric(4, 1, 4);
		add(4, 2, rows[4].secondLabel, rows[4].secondValue, quiet);
		metric(5, 0, 6);
	}

	const int material = ResolvePlate(Memory, size, sw, sh);
	if (material < 0) return false;
	int x = 0, y = 0;
	HudFinalizePos(&memoryHud.absolute, &memoryHud.x, &memoryHud.y,
		memoryHud.align, sw, sh, size.w, size.h, &x, &y);
	// Keep only the copper manifold from the art; the diagnostics share one uninterrupted shelf.
	if (!DrawPlatePart(Memory, material, x, y, size, {0,0,19,100}, {0,0,92,194})) return false;
	FillPlateArea(x, y, size, {19,4,98,97}, 24, 20, 18, 108);
	FillPlateArea(x, y, size, {19,3,98,5}, 181, 124, 82, 150);
	FillPlateArea(x, y, size, {19,97,98,99}, 90, 74, 64, 120);
	if (full) FillPlateArea(x, y, size, {22,38,96,39}, 174, 131, 94, 110);

	for (int i = 0; i < count; ++i) {
		const auto& c = cells[i];
		const int textY = CenterY(y, size, c.area, c.height);
		const COLORREF labelColor = i == 0 ? RGB(227, 185, 139) : RGB(177, 184, 191);
		SurfTextAt(c.font, x + Px(size.w, c.area.left), textY, labelColor, c.label);
		SurfTextAt(c.font, x + Px(size.w, c.area.right) - c.valueWidth, textY, c.color, c.value);
	}
	return true;
}

void MemoryHudPaint() {
	const bool preview = HudMenuPage(kMenuPageMemoryHud);
	if (!HudWantsDraw(memoryHud.enabled, kMenuPageMemoryHud)) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || !MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh)) return;
	if (memoryHud.texture && MemoryHudPaintTexture(sw, sh, preview)) return;
	MemoryHudPaintLayout(sw, sh, preview, memoryHud.style != 0);
}

void MemoryHudResetRuntime() {
	g_memoryClearDcPending.store(false, std::memory_order_release);
	g_memoryClearDcManual.store(false, std::memory_order_release);
	MemoryHudClearSample();
}

int MemoryHudBridgeState() {
	return g_memoryBridgeState;
}

void MemoryHudToggleAutoClear() {
	g_optClientAutoClearDatacache = !g_optClientAutoClearDatacache;
	if (!g_optClientAutoClearDatacache)
		g_memoryClearDcPending.store(false, std::memory_order_release);
}

void MemoryHudRequestManualClear() {
	g_memoryClearDcManual.store(true, std::memory_order_release);
}

void MemoryHudApplyEdit(MemoryHudEdit edit, int direction) {
	switch (edit) {
	case MemoryHudEdit::Toggle:
		memoryHud.enabled = !memoryHud.enabled;
		g_memoryHudSampleAt = 0;
		if (!memoryHud.enabled && !HudSuitePartEnabled(HudPartMemory) && !g_optClientAutoClearDatacache) MemoryHudClearSample();
		ClampMemoryHud();
		break;
	case MemoryHudEdit::ResetPosition: {
		constexpr MemoryHudSettings defaults;
		memoryHud.align = defaults.align;
		memoryHud.absolute = defaults.absolute;
		memoryHud.x = defaults.x;
		memoryHud.y = defaults.y;
		break;
	}
	case MemoryHudEdit::CycleInfo:
		memoryHud.info = memoryHud.info ? 0 : 1;
		g_memoryHudSampleAt = 0;
		if (!memoryHud.info) MemoryHudSetScanWanted(false);
		break;
	case MemoryHudEdit::CycleStyle:
		memoryHud.style = memoryHud.style ? 0 : 1;
		break;
	case MemoryHudEdit::ToggleTexture:
		memoryHud.texture = !memoryHud.texture;
		break;
	case MemoryHudEdit::AdjustFont:
		memoryHud.font = ClampAdd(memoryHud.font, direction * kHudFontStep, kHudFontMin, kHudFontMax);
		break;
	case MemoryHudEdit::AdjustScale:
		memoryHud.scale = ClampAdd(memoryHud.scale, direction * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		break;
	}
}
