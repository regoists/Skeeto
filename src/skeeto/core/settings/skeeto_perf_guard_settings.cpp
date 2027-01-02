#include "settings/skeeto_perf_guard_settings.h"
#include "clientux/system/skeeto_crash_guard_runtime.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "settings/skeeto_settings_registry.h"
#include "hud/satellite/skeeto_cache_offload_hud.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_settings_save_schedule.h"

#include <Windows.h>
#include <algorithm>

bool g_optClientPerf[kClientPerfGroupCount]{};
bool g_optClientAutoClearDatacache = false;
int g_optCrashGuardCacheMb = 0;
int g_optCrashGuardIndexCount = 0;
bool g_optCrashGuardAutoClearDecals = false;
int g_optCrashGuardClearDecalsInterval = 60;
static CacheOffloadSettings s_cacheOffload;
const CacheOffloadSettings& g_cacheOffload = s_cacheOffload;

void ClampCacheOffloadHud() {
	auto& pos = s_cacheOffload.position;
	pos.align = std::clamp(pos.align, 0, 3);
	ClampHudAbsCoord(pos.absolute, &pos.x, &pos.y, 0, 600);
	HudClampFont(&s_cacheOffload.font);
	s_cacheOffload.scale = HudClampScale(s_cacheOffload.scale);
}

void CacheOffloadApplyEdit(CacheOffloadEdit edit, int direction) {
	auto& options = s_cacheOffload;
	switch (edit) {
	case CacheOffloadEdit::Toggle:
		options.enabled = !options.enabled;
		break;
	case CacheOffloadEdit::ToggleHud:
		options.hud = !options.hud;
		break;
	case CacheOffloadEdit::Scale:
		options.scale += direction * kHudScaleStep;
		break;
	case CacheOffloadEdit::Font:
		options.font += direction * kHudFontStep;
		break;
	case CacheOffloadEdit::ResetPosition:
		options.position = {};
		break;
	}
	if (edit != CacheOffloadEdit::Toggle) ClampCacheOffloadHud();
	CacheOffloadHudInvalidateFont();
	RequestDeferredSettingsSave(GetTickCount() + 400u);
}

void CacheOffloadHudNudge(int dx, int dy) {
	auto& pos = s_cacheOffload.position;
	HudNudgeAbs(&pos.absolute, &pos.x, &pos.y, pos.align, dx, dy);
}

void CacheOffloadHudPlace(int sw, int sh, int w, int h, int* x, int* y) {
	auto& pos = s_cacheOffload.position;
	HudFinalizePos(&pos.absolute, &pos.x, &pos.y, pos.align, sw, sh, w, h, x, y);
}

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
	CacheOffloadHudInvalidateFont();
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
	SkeetoField("cache_offload_enabled", s_cacheOffload.enabled),
	SkeetoField("cache_offload_hud", s_cacheOffload.hud),
	SkeetoField("cache_offload_hud_font", s_cacheOffload.font),
	SkeetoField("cache_offload_hud_scale", s_cacheOffload.scale),
	SkeetoField("cache_offload_hud_align", s_cacheOffload.position.align),
	SkeetoField("cache_offload_hud_abs", s_cacheOffload.position.absolute),
	SkeetoField("cache_offload_hud_x", s_cacheOffload.position.x),
	SkeetoField("cache_offload_hud_y", s_cacheOffload.position.y),
};

struct PerfGuardSettingsReg {
	PerfGuardSettingsReg() {
		SkeetoSettingsRegisterFields("perf_guard", kPerfGuardFields, nullptr, &PerfGuardSettingsResetDefaults, true);
	}
};
static PerfGuardSettingsReg g_perfGuardSettingsReg;
