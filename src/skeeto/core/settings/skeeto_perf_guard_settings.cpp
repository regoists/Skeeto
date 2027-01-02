#include "settings/skeeto_perf_guard_settings.h"
#include "clientux/system/skeeto_crash_guard_runtime.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "settings/skeeto_settings_registry.h"
#include "hud/satellite/skeeto_cache_offload_hud.h"

bool g_optClientPerf[kClientPerfGroupCount]{};
bool g_optClientAutoClearDatacache = false;
int g_optCrashGuardCacheMb = 0;
int g_optCrashGuardIndexCount = 0;
bool g_optCrashGuardAutoClearDecals = false;
int g_optCrashGuardClearDecalsInterval = 60;
bool g_optCacheOffload = false;

static int PerfGuardNormalizeMb(int value) {
	return value == 512 || value == 1024 || value == 2048 ? value : 0;
}

static int PerfGuardNormalizeIndex(int value) {
	return value == 32768 || value == 65535 || value == 131072 ? value : 0;
}

static void PerfGuardSettingsResetDefaults() {
	g_optClientAutoClearDatacache = false;
	g_optCrashGuardCacheMb = 0;
	g_optCrashGuardIndexCount = 0;
	g_optCrashGuardAutoClearDecals = false;
	g_optCrashGuardClearDecalsInterval = 60;
	CrashGuardResetDecalSchedule();
	g_optCacheOffload = false;
	CacheOffloadHudResetSettings();
	for (int i = 0; i < kClientPerfGroupCount; ++i) g_optClientPerf[i] = false;
	ClientPerfResetSchedule();
}

static const SkeetoSettingsField kPerfGuardFields[] = {
	SkeetoField("client_perf_particles", g_optClientPerf[0]),
	SkeetoField("client_perf_bones", g_optClientPerf[1]),
	SkeetoField("client_perf_render", g_optClientPerf[2]),
	SkeetoField("client_perf_sound", g_optClientPerf[3]),
	SkeetoField("client_perf_listen_net", g_optClientPerf[4]),
	SkeetoField("client_auto_clear_datacache", g_optClientAutoClearDatacache),
	SkeetoField("crashguard_datacache_mb", g_optCrashGuardCacheMb).Normalize(&PerfGuardNormalizeMb),
	SkeetoField("crashguard_index_buffer_size", g_optCrashGuardIndexCount).Normalize(&PerfGuardNormalizeIndex),
	SkeetoField("crashguard_auto_clear_decals", g_optCrashGuardAutoClearDecals),
	SkeetoField("crashguard_clear_decals_interval", g_optCrashGuardClearDecalsInterval).Normalize([](int v) -> int { return (v == 30 || v == 90 || v == 120) ? v : 60; }),
	SkeetoField("cache_offload_enabled", g_optCacheOffload),
	SkeetoField("cache_offload_hud", g_optCacheOffloadHud),
	SkeetoField("cache_offload_hud_font", g_cacheHudFont),
	SkeetoField("cache_offload_hud_scale", g_cacheHudScale),
	SkeetoField("cache_offload_hud_align", g_cacheHudAlign),
	SkeetoField("cache_offload_hud_abs", g_cacheHudAbs),
	SkeetoField("cache_offload_hud_x", g_cacheHudOffX),
	SkeetoField("cache_offload_hud_y", g_cacheHudOffY),
};

struct PerfGuardSettingsReg {
	PerfGuardSettingsReg() {
		SkeetoSettingsRegisterFields("perf_guard", kPerfGuardFields, nullptr, &PerfGuardSettingsResetDefaults, true);
	}
};
static PerfGuardSettingsReg g_perfGuardSettingsReg;
