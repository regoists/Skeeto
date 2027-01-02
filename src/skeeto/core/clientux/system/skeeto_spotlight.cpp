#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_engine_view.h"
#include "bus/helpers/skeeto_engine_trace.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "bus/skeeto_paint_snapshot.h"
#include "bus/engine/skeeto_netvars.h"
#include "clientux/system/skeeto_spotlight.h"
#include "shared/skeeto_trace_types.h"
#include <atomic>

float SpotlightClampedOffset(const float* eye);

// SpotlightVision nest. Paint-thread Tick; dlight pointer dies on map change (Reset).
// Tick never issues commands or saves settings.

struct SpotlightColorRGBExp32 { uint8_t r, g, b; int8_t exponent; };
struct SpotlightDlight {
	int flags;
	float origin[3];
	float radius;
	SpotlightColorRGBExp32 color;
	float die;
	float decay;
	float minlight;
	int key;
	int style;
	float direction[3];
	float innerAngle;
	float outerAngle;
};
static_assert(sizeof(SpotlightDlight) == 64, "Source dlight_t layout mismatch");
using SpotlightAllocDlightFn = SpotlightDlight*(__thiscall*)(void*, int);

static void* g_spotlightEffects = nullptr;
static SpotlightAllocDlightFn g_spotlightAllocFn = nullptr;
static bool g_spotlightBackendTried = false;
static bool g_spotlightBackendUnavailableLogged = false;
static bool g_spotlightLightLive = false;
static DWORD g_spotlightRetryAt = 0;
static int g_spotlightFaults = 0;
static constexpr float kSpotlightRefreshInterval = 0.033f;

static SpotlightAllocDlightFn SpotlightVisionAllocFn() {
	if (g_spotlightAllocFn) return g_spotlightAllocFn;
	const DWORD now = GetTickCount();
	if (g_spotlightRetryAt && (LONG)(now - g_spotlightRetryAt) < 0) return nullptr;
	g_spotlightRetryAt = 0;
	if (!g_spotlightBackendTried) {
		g_spotlightBackendTried = true;
		g_spotlightEffects = GetIface("engine.dll", "VEngineEffects001");
		if (g_spotlightEffects && IfaceAlive(g_spotlightEffects)) {
			auto fn = (SpotlightAllocDlightFn)VGet(g_spotlightEffects, 4);
			if (fn && IsExec((void*)fn)) {
				g_spotlightAllocFn = fn;
				Log("Spotlight backend initialized (VEngineEffects001 keyed dlight)");
				return fn;
			}
		}
		g_spotlightEffects = nullptr;
		g_spotlightRetryAt = now + 5000;
		if (!g_spotlightBackendUnavailableLogged) {
			g_spotlightBackendUnavailableLogged = true;
			Log("Spotlight backend unavailable");
		}
		return nullptr;
	}
	if (!g_spotlightEffects || !IfaceAlive(g_spotlightEffects)) {
		g_spotlightEffects = nullptr;
		g_spotlightBackendTried = false;
		g_spotlightRetryAt = now + 5000;
		return nullptr;
	}
	auto fn = (SpotlightAllocDlightFn)VGet(g_spotlightEffects, 4);
	if (fn && IsExec((void*)fn)) {
		g_spotlightAllocFn = fn;
		return fn;
	}
	return nullptr;
}

static SpotlightDlight* SpotlightVisionAlloc() {
	auto fn = SpotlightVisionAllocFn();
	if (!fn) return nullptr;
	SpotlightDlight* light = nullptr;
	__try {
		light = fn(g_spotlightEffects, kSpotlightVisionKey);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		++g_spotlightFaults;
		g_spotlightAllocFn = nullptr;
		g_spotlightEffects = nullptr;
		g_spotlightBackendTried = false;
		g_spotlightRetryAt = GetTickCount() + 2000;
		Log("Spotlight alloc fault #%d — retrying", g_spotlightFaults);
	}
	if (!light || !PtrCommitted(light) || !PtrCommitted((uint8_t*)light + sizeof(*light) - 1)) return nullptr;
	return light;
}

void SpotlightVisionDestroy() {
	if (!g_spotlightLightLive) return;
	SpotlightDlight* light = SpotlightVisionAlloc();
	if (light) {
		light->radius = 0.f;
		light->decay = 0.f;
		light->die = EngClientCurTime() - 0.01f;
	}
	g_spotlightLightLive = false;
	Log("Spotlight disabled");
}

void SpotlightVisionReset() {
	// Map transitions clear renderer-owned dlights. Never carry a returned pointer.
	g_spotlightLightLive = false;
}

// Edge-only diagnostics: when the light silently disappears in the field, a
// single "paused" line per reason change in skeeto.log is the cheapest way to
// tell why. Same reason never logs twice in a row; success resets the edge.
static void SpotlightVisionPauseLog(const char* reason) {
	static const char* s_last = nullptr;
	if (s_last == reason) return;
	s_last = reason;
	if (reason) Log("Spotlight paused: %s", reason);
}

bool SpotlightVisionNeedsTick() {
	return g_spotlight.enabled || g_spotlightLightLive;
}

void SpotlightVisionTick() {
	if (!g_spotlight.enabled) {
		SpotlightVisionPauseLog(nullptr);
		SpotlightVisionDestroy();
		return;
	}
	if (!SkeetoFeaturesOn()
		|| !g_paintInGame.load(std::memory_order_relaxed)
		|| g_paintLoading.load(std::memory_order_relaxed)) {
		SpotlightVisionPauseLog("not-in-game");
		SpotlightVisionDestroy();
		return;
	}
	static DWORD s_nextRefreshMs = 0;
	const DWORD nowMs = GetTickCount();
	if (g_spotlightLightLive && s_nextRefreshMs && (LONG)(nowMs - s_nextRefreshMs) < 0) return;
	s_nextRefreshMs = nowMs + (DWORD)(kSpotlightRefreshInterval * 1000.f);
	const int local = EngLocal();
	if (local <= 0 || local > 64 || g_offLifeState < 0 || g_offLifeState > 0x4000
		|| g_offTeam < 0 || g_offTeam > 0x4000) {
		SpotlightVisionPauseLog("player-entity");
		SpotlightVisionDestroy();
		return;
	}
	void* me = EntGet(local);
	if (!EntReadable(me)) {
		SpotlightVisionPauseLog("player-entity");
		SpotlightVisionDestroy();
		return;
	}
	const uint8_t* base = (const uint8_t*)me;
	const int life = *(const uint8_t*)(base + g_offLifeState);
	const int team = *(const int*)(base + g_offTeam);
	int observer = 0;
	if (g_offObserverMode >= 0 && g_offObserverMode <= 0x4000)
		observer = *(const int*)(base + g_offObserverMode);
	if (life != 0 || team != 2 || observer != 0) {
		SpotlightVisionPauseLog("dead-or-spectator");
		SpotlightVisionDestroy();
		return;
	}
	float pos[3]{};
	if (!LocalEyePos(pos)) {
		SpotlightVisionPauseLog("no-eye-position");
		SpotlightVisionDestroy();
		return;
	}
	pos[2] += SpotlightClampedOffset(pos);
	SpotlightDlight* light = SpotlightVisionAlloc();
	if (!light) {
		SpotlightVisionPauseLog("dlight-unavailable");
		return;
	}
	const SpotlightBeam& beam = g_spotlight.beam;
	float brightnessScale = (float)beam.brightnessPct / 100.f;
	int8_t brightnessExponent = 0;
	if (brightnessScale > 1.f) {
		brightnessScale *= 0.5f;
		brightnessExponent = 1;
	}
	const auto scale = [brightnessScale](int c) -> uint8_t {
		float v = (float)c * brightnessScale;
		if (v < 0.f) v = 0.f;
		if (v > 255.f) v = 255.f;
		return (uint8_t)(v + 0.5f);
	};
	light->flags = 0;
	light->origin[0] = pos[0]; light->origin[1] = pos[1]; light->origin[2] = pos[2];
	light->radius = (float)beam.radius;
	light->color.r = scale(beam.color.r);
	light->color.g = scale(beam.color.g);
	light->color.b = scale(beam.color.b);
	light->color.exponent = brightnessExponent;
	light->die = EngClientCurTime() + 0.20f;
	light->decay = 0.f;
	light->minlight = 0.f;
	light->key = kSpotlightVisionKey;
	light->style = 0;
	light->direction[0] = 0.f; light->direction[1] = 0.f; light->direction[2] = -1.f;
	light->innerAngle = 0.f;
	light->outerAngle = 0.f;
	g_spotlightLightLive = true;
	SpotlightVisionPauseLog(nullptr);
}

float SpotlightClampedOffset(const float* eye) {
	static DWORD s_nextProbeAt = 0;
	static float s_lastEye[3] = {};
	static float s_offset = kSpotlightVisionCfg.verticalOffset;
	static bool s_deepLogged = false;
	if (!eye) return s_offset;
	const DWORD now = GetTickCount();
	float dx = eye[0] - s_lastEye[0]; if (dx < 0.f) dx = -dx;
	float dy = eye[1] - s_lastEye[1]; if (dy < 0.f) dy = -dy;
	float dz = eye[2] - s_lastEye[2]; if (dz < 0.f) dz = -dz;
	const bool moved = dx > 24.f || dy > 24.f || dz > 24.f;
	if (s_nextProbeAt && !moved && (LONG)(now - s_nextProbeAt) < 0) return s_offset;
	s_nextProbeAt = now + 250;
	s_lastEye[0] = eye[0]; s_lastEye[1] = eye[1]; s_lastEye[2] = eye[2];
	float end[3] = { eye[0], eye[1], eye[2] + kSpotlightVisionCfg.verticalOffset + 16.f };
	TraceResultPod tr{};
	if (!EngTraceLineWorld(eye, end, kMaskShot, &tr)) return s_offset;
	float next = kSpotlightVisionCfg.verticalOffset;
	if (tr.fraction < 1.f) {
		next = tr.endpos[2] - 10.f - eye[2];
		if (next < 12.f) next = 12.f;
	}
	const bool deep = next <= 40.f;
	if (deep != s_deepLogged) {
		s_deepLogged = deep;
		if (deep) Log("Spotlight origin clamped under low ceiling (%.0f units above eye)", next);
		else if (next < kSpotlightVisionCfg.verticalOffset) Log("Spotlight origin back to full height (%.0f units above eye)", next);
		else Log("Spotlight origin back to full height");
	}
	s_offset = next;
	return s_offset;
}
