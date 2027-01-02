#include "settings/skeeto_perf_guard_settings.h"
#include "clientux/system/skeeto_crash_guard_runtime.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "settings/skeeto_settings_registry.h"
#include "hud/satellite/skeeto_cache_offload_hud.h"
#include "hud/satellite/skeeto_memory_hud.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "settings/skeeto_settings_save_schedule.h"

#include <Windows.h>
#include <algorithm>

static bool s_clientPerf[kClientPerfGroupCount]{};
const bool (&g_optClientPerf)[kClientPerfGroupCount] = s_clientPerf;
static bool s_autoClearDatacache = false;
const bool& g_optClientAutoClearDatacache = s_autoClearDatacache;
static CrashGuardSettings s_crashGuard;
const CrashGuardSettings& g_crashGuard = s_crashGuard;
static CacheOffloadSettings s_cacheOffload;
const CacheOffloadSettings& g_cacheOffload = s_cacheOffload;

void ClientPerfToggleGroup(ClientPerfGroup group) {
	s_clientPerf[group] = !s_clientPerf[group];
	ClientPerfPump(true);
	SaveSettings();
}

void MemoryHudToggleAutoClear() {
	s_autoClearDatacache = !s_autoClearDatacache;
	if (!s_autoClearDatacache) MemoryHudCancelAutoClear();
}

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

// A zero step validates an INI value with the same choices as the menu.
// Each cycle starts at its safe default.
static constexpr int kCacheMb[] = {0, 512, 1024, 2048};
static constexpr int kIndexCounts[] = {0, 32768, 65535, 131072};
static constexpr int kDecalIntervals[] = {60, 90, 120, 30};

template <std::size_t N>
static int GuardChoice(const int (&choices)[N], int value, int direction = 0) {
	constexpr int count = static_cast<int>(N);
	for (int i = 0; i < count; ++i)
		if (choices[i] == value) return choices[(i + direction + count) % count];
	return choices[0];
}

void CrashGuardCycleLimit(CrashGuardLimit limit, int direction) {
	if (limit == CrashGuardLimit::Datacache)
		s_crashGuard.cacheMb = GuardChoice(kCacheMb, s_crashGuard.cacheMb, direction);
	else
		s_crashGuard.indexCount = GuardChoice(kIndexCounts, s_crashGuard.indexCount, direction);
	RequestDeferredSettingsSave(GetTickCount() + 400u);
}

void CrashGuardToggleDecalCleanup() {
	s_crashGuard.autoClearDecals = !s_crashGuard.autoClearDecals;
	if (s_crashGuard.autoClearDecals) CrashGuardResetDecalSchedule();
	SaveSettings();
}

void CrashGuardCycleDecalInterval(int direction) {
	s_crashGuard.clearDecalsInterval = GuardChoice(kDecalIntervals, s_crashGuard.clearDecalsInterval, direction);
	SaveSettings();
}

// Field defaults have already been restored by the settings registry.
static void PerfGuardResetRuntime() {
	CrashGuardResetDecalSchedule();
	CacheOffloadHudInvalidateFont();
	ClientPerfResetSchedule();
}

static const SkeetoSettingsField kPerfGuardFields[] = {
	SkeetoField("client_perf_particles", s_clientPerf[kClientPerfParticles]),
	SkeetoField("client_perf_bones", s_clientPerf[kClientPerfBones]),
	SkeetoField("client_perf_render", s_clientPerf[kClientPerfRender]),
	SkeetoField("client_perf_sound", s_clientPerf[kClientPerfSound]),
	SkeetoField("client_perf_listen_net", s_clientPerf[kClientPerfListenNet]),
	SkeetoField("client_auto_clear_datacache", s_autoClearDatacache),
	SkeetoField("crashguard_datacache_mb", s_crashGuard.cacheMb).Normalize([](int v) { return GuardChoice(kCacheMb, v); }),
	SkeetoField("crashguard_index_buffer_size", s_crashGuard.indexCount).Normalize([](int v) { return GuardChoice(kIndexCounts, v); }),
	SkeetoField("crashguard_auto_clear_decals", s_crashGuard.autoClearDecals),
	SkeetoField("crashguard_clear_decals_interval", s_crashGuard.clearDecalsInterval).Normalize([](int v) { return GuardChoice(kDecalIntervals, v); }),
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
		SkeetoSettingsRegisterFields("perf_guard", kPerfGuardFields, nullptr, &PerfGuardResetRuntime, true);
	}
};
static PerfGuardSettingsReg g_perfGuardSettingsReg;
