#include "clientux/system/skeeto_force_cvars.h"
#include "bus/skeeto_world_state.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_feature_gate.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "clientux/system/skeeto_idle_flashlight.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "bus/skeeto_paint_snapshot.h"
#include "hud/team/skeeto_survivor_glow.h"
#include "settings/skeeto_client_visual_settings.h"
#include "settings/skeeto_clientux_settings.h"
#include "settings/skeeto_glow_settings.h"
#include "settings/skeeto_listen_local_settings.h"
#include "shared/skeeto_client_perf_types.h"
#include "shared/skeeto_fcvar_bits.h"
#include "settings/skeeto_perf_guard_settings.h"
#include "shared/skeeto_runtime.h"
#include "view/skeeto_xhair_style.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstring>

static bool g_localDebugHitboxesApplied = false;

void ClientUxForceCvarsOnMapEnter() {
	// The new map no longer carries the pin applied to the previous server.
	g_localDebugHitboxesApplied = false;
}

// Optional client-side renderer pins.  Values are captured once per cvar and
// restored when the corresponding option is disabled; writes happen only on
// menu toggles and the first non-loading map Paint on the game thread.
static struct {
	bool fogOverride = false; int fogOverrideValue = 0;
	bool fogEnd = false; float fogEndValue = 0.f;
	bool fogEndSkybox = false; int fogEndSkyboxValue = 0;
	bool fogMaxDensity = false; float fogMaxDensityValue = 0.f;
	bool farz = false; float farzValue = 0.f;
	bool meleeSwing = false; int meleeSwingValue = 0;
	bool noiseLevel = false; int noiseLevelValue = 0;
	bool spawnAreas = false; int spawnAreasValue = 0;
	bool footsteps = false; int footstepsValue = 0;
	bool infernoDebug = false; int infernoDebugValue = 0;
	bool chainsawDebug = false; int chainsawDebugValue = 0;
	bool showSwings = false; int showSwingsValue = 0;
	bool explosiveRadius = false; int explosiveRadiusValue = 0;
	bool tongueDebug = false; int tongueDebugValue = 0;
	bool tankRockDebug = false; int tankRockDebugValue = 0;
	bool vomitDebug = false; int vomitDebugValue = 0;
	bool flashlightAttach = false; int flashlightAttachValue = 0;
	bool flashlightConstant = false; float flashlightConstantValue = 0.f;
	bool flashlightFar = false; float flashlightFarValue = 0.f;
	bool flashlightFov = false; float flashlightFovValue = 0.f;
	bool flashlightBrightness = false; float flashlightBrightnessValue = 0.f;
	bool flashlightMuzzle = false; int flashlightMuzzleValue = 0;
	bool muzzleflashLight = false; int muzzleflashLightValue = 0;
	bool shadowRenderDist = false; int shadowRenderDistValue = 0;
	bool verticalPunch = false; float verticalPunchValue = 0.f;
	bool rainDensity = false; float rainDensityValue = 0.f;
	bool snowParticles = false; int snowParticlesValue = 0;
	bool fullbright = false; int fullbrightValue = 0;
	bool firstPersonTracers = false; int firstPersonTracersValue = 0;
	bool gunDebugSpread = false; int gunDebugSpreadValue = 0;
	bool glowBrightness = false; float glowBrightnessValue = 0.f;
	bool glowBlur = false; float glowBlurValue = 0.f;
	bool glowState[kGlowStateCvarCount][3]{};
	float glowStateValue[kGlowStateCvarCount][3]{};
	bool modelDecals = false; int modelDecalsValue = 0;
	bool colorCorrection = false; int colorCorrectionValue = 0;
	bool colorCorrectionEntities = false; int colorCorrectionEntitiesValue = 0;
	bool scorch = false; int scorchValue = 0;
	bool incapRoll = false; float incapRollValue = 0.f;
} g_forceCvarSnap;

static void ClientUxForceWriteInt(const char* name, int value) {
	void* var = CvarFind(name);
	if (!var) return;
	int n = 0;
	float f = 0.f;
	if (CvarReadPair(var, &n, &f) && n == value && fabsf(f - (float)value) < 0.001f)
		return;
	CvarSetInt(name, value);
}

static void ClientUxForceWriteFloat(const char* name, float value) {
	void* var = CvarFind(name);
	if (!var) return;
	int n = 0;
	float f = 0.f;
	if (CvarReadPair(var, &n, &f) && fabsf(f - value) < 0.001f)
		return;
	CvarSetFloatValue(name, value);
}

// SkeetoScript Client Perf Presets: independent snap table (not g_listenSnaps).
// Hard-ban: never write mod_load_anims/mesh/vcollide_async (owned by fast-load).
struct ClientPerfEntry {
	unsigned char group;
	bool asFloat;
	const char* name;
	float target;
};
static constexpr ClientPerfEntry kClientPerfEntries[] = {
	{ kClientPerfParticles, false, "cl_particle_fallback_multiplier", 2.f },
	{ kClientPerfParticles, false, "cl_particle_fallback_base", 2.f },
	{ kClientPerfParticles, false, "cl_particle_batch_mode", 2.f },
	{ kClientPerfParticles, false, "mat_reduceparticles", 1.f },
	{ kClientPerfBones, false, "cl_phys_maxticks", 3.f },
	{ kClientPerfBones, false, "anim_3wayblend", 0.f },
	{ kClientPerfBones, false, "BlendBonesMode", 0.f },
	{ kClientPerfBones, false, "phys_enable_experimental_optimizations", 1.f },
	{ kClientPerfBones, false, "phys_enable_simd_optimizations", 1.f },
	{ kClientPerfBones, false, "cl_use_simd_bones", 1.f },
	{ kClientPerfBones, false, "cl_simdbones", 1.f },
	{ kClientPerfBones, false, "r_jiggle_bones", 0.f },
	{ kClientPerfBones, false, "rope_wind_dist", 0.f },
	{ kClientPerfRender, false, "r_shadow_deferred_simd", 1.f },
	{ kClientPerfRender, false, "fast_fogvolume", 1.f },
	{ kClientPerfRender, false, "mat_framebuffercopyoverlaysize", 0.f },
	{ kClientPerfRender, false, "mat_forcehardwaresync", 0.f },
	{ kClientPerfRender, false, "mat_maxframelatency", 0.f },
	{ kClientPerfRender, false, "r_fastzreject", -1.f },
	{ kClientPerfRender, false, "cl_perf_wizard_enable", 1.f },
	{ kClientPerfRender, false, "in_usekeyboardsampletime", 0.f },
	{ kClientPerfSound, false, "snd_spatialize_roundrobin", 1.f },
	{ kClientPerfSound, false, "snd_async_fullyasync", 1.f },
	{ kClientPerfSound, false, "snd_mix_async", 1.f },
	{ kClientPerfSound, false, "dsp_slow_cpu", 1.f },
	{ kClientPerfListenNet, false, "sv_client_min_interp_ratio", -1.f },
	{ kClientPerfListenNet, true, "cl_interp_npcs", 0.1f },
	{ kClientPerfListenNet, false, "sv_consistency", 0.f },
	{ kClientPerfListenNet, false, "sv_pure", 0.f },
};
static constexpr int kClientPerfEntryCount = (int)_countof(kClientPerfEntries);
struct ClientPerfSnap { bool have; int n; float f; };
static ClientPerfSnap g_clientPerfSnaps[kClientPerfEntryCount]{};

static DWORD g_clientPerfNextAt = 0;

void ClientPerfResetSchedule() {
	g_clientPerfNextAt = 0;
}

void ClientPerfPump(bool force) {
	// Invalidate first so an unavailable Cvar interface defers the forced pass.
	if (force) ClientPerfResetSchedule();
	if (!g_run.load(std::memory_order_relaxed) || !g_cvar) return;
	const DWORD now = GetTickCount();
	if (g_clientPerfNextAt && (LONG)(now - g_clientPerfNextAt) < 0) return;
	g_clientPerfNextAt = now + 500;
	const bool features = SkeetoFeaturesOn();
	const bool host = ListenDetectHost();
	for (int i = 0; i < kClientPerfEntryCount; ++i) {
		const ClientPerfEntry& e = kClientPerfEntries[i];
		if (!e.name || !_strnicmp(e.name, "mod_load_", 9)) continue; // hard ban
		ClientPerfSnap& snap = g_clientPerfSnaps[i];
		bool on = features && e.group < kClientPerfGroupCount && g_optClientPerf[e.group];
		if (e.group == kClientPerfListenNet) {
			if (!host) on = false;
			// Local listen "allow 0 lerp" owns sv_client_min_interp_ratio.
			if (!_stricmp(e.name, "sv_client_min_interp_ratio") && g_optLocalAllow0Lerp)
				on = false;
		}
		if (!on && !snap.have) continue;
		void* var = CvarFind(e.name);
		if (!on) {
			if (snap.have && var) {
				if (e.asFloat) ClientUxForceWriteFloat(e.name, snap.f);
				else ClientUxForceWriteInt(e.name, snap.n);
			}
			snap.have = false;
			continue;
		}
		if (!var) continue;
		if (!snap.have) {
			int n = 0; float f = 0.f;
			if (!CvarReadPair(var, &n, &f)) continue;
			snap.n = n;
			snap.f = f;
			snap.have = true;
		}
		if (e.asFloat) ClientUxForceWriteFloat(e.name, e.target);
		else ClientUxForceWriteInt(e.name, (int)e.target);
	}
}

static bool ClientUxMeleeSwingWritable() {
	static bool warned = false;
	void* var = CvarFind("melee_show_swing");
	if (!var) {
		if (!warned) {
			warned = true;
			Log("force cvar: melee_show_swing unavailable (not a client cvar on this build)");
		}
		return false;
	}
	const int flags = CvarFlagsOf(var);
	// A replicated/server-owned cvar cannot be changed by a client in a remote
	// session.  The listen host is the server process, so it remains writable.
	if (!ListenDetectHost() && (flags & (kFCvarReplicated | kFCvarGameDll))) {
		if (!warned) {
			warned = true;
			Log("force cvar: melee_show_swing is server-owned; remote client cannot change it");
		}
		return false;
	}
	return true;
}

void ClientUxApplyForceCvars(bool force) {
	(void)force;
	if (!g_run.load(std::memory_order_relaxed) || !g_cvar) return;
	const bool features = SkeetoFeaturesOn();
	if (g_optClientNoGroundCorpses || ClientUxCorpseLimitOwned()) ClientUxApplyNoCorpseCvars(force);

	auto intPin = [&](const char* name, bool on, bool& have, int& saved, int target) {
		void* var = CvarFind(name);
		if (!on) {
			if (have && var) ClientUxForceWriteInt(name, saved);
			if (have && var) have = false;
			return;
		}
		if (!var) return;
		if (!have) {
			int n = 0; float f = 0.f;
			if (!CvarReadPair(var, &n, &f)) return;
			saved = n;
			have = true;
		}
		ClientUxForceWriteInt(name, target);
	};
	auto floatPin = [&](const char* name, bool on, bool& have, float& saved, float target) {
		void* var = CvarFind(name);
		if (!on) {
			if (have && var) ClientUxForceWriteFloat(name, saved);
			if (have && var) have = false;
			return;
		}
		if (!var) return;
		if (!have) {
			int n = 0; float f = 0.f;
			if (!CvarReadPair(var, &n, &f)) return;
			saved = f;
			have = true;
		}
		ClientUxForceWriteFloat(name, target);
	};
	auto brightnessPin = [&](bool on, bool& have, float& saved, float target) {
		if (!on) {
			if (have) IdleFlashlightBrightWrite(saved);
			have = false;
			return;
		}
		if (!have) {
			if (!IdleFlashlightDeferredBrightness(saved)) {
				void* var = CvarFind("r_flashlightbrightness");
				if (!var || !CvarReadPair(var, nullptr, &saved)) return;
			}
			have = true;
		}
		IdleFlashlightBrightWrite(target);
	};
	auto relativeFloatPin = [&](const char* name, bool on, bool& have, float& saved, int pct) {
		void* var = CvarFind(name);
		if (!on) {
			if (have && var) ClientUxForceWriteFloat(name, saved);
			if (have && var) have = false;
			return;
		}
		if (!var) return;
		if (!have) {
			int n = 0; float f = 0.f;
			if (!CvarReadPair(var, &n, &f) || f != f) return;
			saved = f;
			have = true;
		}
		ClientUxForceWriteFloat(name, saved * (float)pct / 100.f);
	};

	const bool fog = g_optClientForceFog && features;
	intPin("fog_override", fog, g_forceCvarSnap.fogOverride,
		g_forceCvarSnap.fogOverrideValue, 1);
	floatPin("fog_end", fog, g_forceCvarSnap.fogEnd,
		g_forceCvarSnap.fogEndValue, 99999.f);
	intPin("fog_endskybox", fog, g_forceCvarSnap.fogEndSkybox,
		g_forceCvarSnap.fogEndSkyboxValue, 0);
	floatPin("fog_maxdensity", fog, g_forceCvarSnap.fogMaxDensity,
		g_forceCvarSnap.fogMaxDensityValue, 0.f);
	floatPin("r_farz", g_optClientForceFarZ && features,
		g_forceCvarSnap.farz, g_forceCvarSnap.farzValue, 999999.f);
	const bool localDebug = features && ListenDetectHost();
	// melee_show_swing is absent or server-owned on some branches.
	intPin("melee_show_swing", g_optClientForceMeleeSwing && localDebug && ClientUxMeleeSwingWritable(),
		g_forceCvarSnap.meleeSwing, g_forceCvarSnap.meleeSwingValue, 1);
	intPin("z_noise_level_display", g_optLocalDebugNoise && localDebug,
		g_forceCvarSnap.noiseLevel, g_forceCvarSnap.noiseLevelValue, 1);
	intPin("z_debug_spawnable_areas", g_optLocalDebugSpawnAreas && localDebug,
		g_forceCvarSnap.spawnAreas, g_forceCvarSnap.spawnAreasValue, 1);
	intPin("sv_showfootsteps", g_optLocalDebugFootsteps > 0 && localDebug,
		g_forceCvarSnap.footsteps, g_forceCvarSnap.footstepsValue, g_optLocalDebugFootsteps);
	intPin("inferno_debug", g_optLocalDebugInferno && localDebug,
		g_forceCvarSnap.infernoDebug, g_forceCvarSnap.infernoDebugValue, 1);
	intPin("chainsaw_debug", g_optLocalDebugChainsaw && localDebug,
		g_forceCvarSnap.chainsawDebug, g_forceCvarSnap.chainsawDebugValue, 1);
	intPin("z_show_swings", g_optLocalDebugShowSwings && localDebug,
		g_forceCvarSnap.showSwings, g_forceCvarSnap.showSwingsValue, 1);
	intPin("upgrade_show_explosive_ammo_radius", g_optLocalDebugExplosiveRadius && localDebug,
		g_forceCvarSnap.explosiveRadius, g_forceCvarSnap.explosiveRadiusValue, 1);
	intPin("tongue_debug", g_optLocalDebugTongue && localDebug,
		g_forceCvarSnap.tongueDebug, g_forceCvarSnap.tongueDebugValue, 1);
	intPin("z_tank_rock_debug", g_optLocalDebugTankRock && localDebug,
		g_forceCvarSnap.tankRockDebug, g_forceCvarSnap.tankRockDebugValue, 1);
	intPin("z_vomit_debug", g_optLocalDebugVomit && localDebug,
		g_forceCvarSnap.vomitDebug, g_forceCvarSnap.vomitDebugValue, 1);
	const bool wantHitboxes = g_optLocalDebugHitboxes && localDebug;
	if (wantHitboxes && !g_localDebugHitboxesApplied) {
		UnlockConCommand("sv_showhitboxes_cursor", kFCvarCheat | kFCvarDevOnly | kFCvarHidden,
			kFCvarClientCmdCanExecute);
		UnlockConCommand("sv_showhitboxes", kFCvarCheat | kFCvarDevOnly | kFCvarHidden,
			kFCvarClientCmdCanExecute);
		EngClientCmd("sv_showhitboxes_cursor");
		g_localDebugHitboxesApplied = true;
	} else if (!wantHitboxes && g_localDebugHitboxesApplied) {
		EngClientCmd("sv_showhitboxes -1");
		g_localDebugHitboxesApplied = false;
	}
	const bool flashlight = g_optClientForceFlashlight && features;
	floatPin("r_flashlightconstant", flashlight,
		g_forceCvarSnap.flashlightConstant, g_forceCvarSnap.flashlightConstantValue, 1.f);
	intPin("r_flashlight_attach_to_viewmodel", flashlight,
		g_forceCvarSnap.flashlightAttach, g_forceCvarSnap.flashlightAttachValue, 0);
	floatPin("r_flashlightfar", flashlight,
		g_forceCvarSnap.flashlightFar, g_forceCvarSnap.flashlightFarValue, 750.f);
	floatPin("r_flashlightfov", flashlight,
		g_forceCvarSnap.flashlightFov, g_forceCvarSnap.flashlightFovValue, 120.f);
	brightnessPin(flashlight,
		g_forceCvarSnap.flashlightBrightness, g_forceCvarSnap.flashlightBrightnessValue,
		(float)g_clientFlashlightBrightnessQ * 0.25f);
	intPin("r_flashlightmuzzleflash", flashlight,
		g_forceCvarSnap.flashlightMuzzle, g_forceCvarSnap.flashlightMuzzleValue, 0);
	intPin("muzzleflash_light", flashlight,
		g_forceCvarSnap.muzzleflashLight, g_forceCvarSnap.muzzleflashLightValue, 0);
	// Some maps leave dynamic-shadow draw distance far too high with a bright
	// flashlight; pin the client cull distance while the force-flashlight pack is on.
	intPin("cl_max_shadow_renderable_dist", flashlight,
		g_forceCvarSnap.shadowRenderDist, g_forceCvarSnap.shadowRenderDistValue, 1);
	floatPin("z_gun_vertical_punch", flashlight,
		g_forceCvarSnap.verticalPunch, g_forceCvarSnap.verticalPunchValue, 0.f);
	const bool noWeather = g_optClientDisableWeather && features;
	floatPin("r_RainParticleDensity", noWeather,
		g_forceCvarSnap.rainDensity, g_forceCvarSnap.rainDensityValue, 0.f);
	intPin("r_SnowParticles", noWeather,
		g_forceCvarSnap.snowParticles, g_forceCvarSnap.snowParticlesValue, 0);
	intPin("mat_fullbright", g_optClientFullbright && features,
		g_forceCvarSnap.fullbright, g_forceCvarSnap.fullbrightValue, 1);
	intPin("inferno_scorch_decals", g_optScorch && features,
		g_forceCvarSnap.scorch, g_forceCvarSnap.scorchValue, 1);
	floatPin("survivor_incapacitated_roll", g_optIncapRoll && features,
		g_forceCvarSnap.incapRoll, g_forceCvarSnap.incapRollValue, -38.f);
	// Vanilla default is 1 (client.dll ConVar string). A previous pin leaves 0 in
	// the live cvar; the snap is process-local, so "off" must not restore that 0.
	const bool noFirstPersonTracers = g_optClientDisableFirstPersonTracers && features;
	if (noFirstPersonTracers) {
		intPin("r_drawtracers_firstperson", true,
			g_forceCvarSnap.firstPersonTracers, g_forceCvarSnap.firstPersonTracersValue, 0);
	} else if (g_forceCvarSnap.firstPersonTracers) {
		if (g_forceCvarSnap.firstPersonTracersValue == 0)
			g_forceCvarSnap.firstPersonTracersValue = 1;
		intPin("r_drawtracers_firstperson", false,
			g_forceCvarSnap.firstPersonTracers, g_forceCvarSnap.firstPersonTracersValue, 0);
	} else {
		static bool s_tracerOffRestored = false;
		if (!s_tracerOffRestored) {
			void* tracerVar = CvarFind("r_drawtracers_firstperson");
			int tracerN = 0;
			float tracerF = 0.f;
			if (tracerVar && CvarReadPair(tracerVar, &tracerN, &tracerF)) {
				s_tracerOffRestored = true;
				if (tracerN == 0) {
					ClientUxForceWriteInt("r_drawtracers_firstperson", 1);
					Log("tracers: option off, restored r_drawtracers_firstperson 1");
				}
			}
		}
	}
	// Fully isolated while never enabled: do not even resolve the debug CVar or
	// query the local entity. Enter this block only to apply it or restore a
	// value captured by an earlier enabled state.
	if (g_optGunDebugSpread || g_forceCvarSnap.gunDebugSpread) {
		const int debugSpreadPlayer = EngLocal();
		intPin("z_gun_debug_spread",
			g_optGunDebugSpread && features && debugSpreadPlayer > 0,
			g_forceCvarSnap.gunDebugSpread, g_forceCvarSnap.gunDebugSpreadValue,
			debugSpreadPlayer);
	}
	const bool glowOwned = features && !g_worldHudRealism && SurvivorGlowWanted();
	relativeFloatPin("cl_glow_brightness", glowOwned && g_survivorGlowBrightnessPct != 100,
		g_forceCvarSnap.glowBrightness, g_forceCvarSnap.glowBrightnessValue,
		g_survivorGlowBrightnessPct);
	relativeFloatPin("cl_glow_blur_scale", glowOwned && g_survivorGlowBlurPct != 100,
		g_forceCvarSnap.glowBlur, g_forceCvarSnap.glowBlurValue,
		g_survivorGlowBlurPct);
	static const char* kGlowStateCvars[kGlowStateCvarCount][3] = {
		{ "cl_glow_infected_vomit_r", "cl_glow_infected_vomit_g", "cl_glow_infected_vomit_b" },
		{ "cl_glow_item_r", "cl_glow_item_g", "cl_glow_item_b" },
		{ "cl_glow_survivor_vomit_r", "cl_glow_survivor_vomit_g", "cl_glow_survivor_vomit_b" },
		{ "cl_glow_item_far_r", "cl_glow_item_far_g", "cl_glow_item_far_b" },
		{ "cl_glow_survivor_health_crit_r", "cl_glow_survivor_health_crit_g", "cl_glow_survivor_health_crit_b" }
	};
	for (int kind = 0; kind < kGlowStateCvarCount; ++kind) {
		const bool configured = g_glowStateColor[kind] >= 0;
		const bool retained = g_forceCvarSnap.glowState[kind][0]
			|| g_forceCvarSnap.glowState[kind][1] || g_forceCvarSnap.glowState[kind][2];
		// The untouched default path performs no CVar lookup or write. Enter only
		// while applying a selected color or restoring a previously captured value.
		if (!configured && !retained) continue;
		const int color = configured ? g_glowStateColor[kind] : 0;
		const float rgb[3] = {
			(float)(color & 0xFF) / 255.f,
			(float)((color >> 8) & 0xFF) / 255.f,
			(float)((color >> 16) & 0xFF) / 255.f
		};
		for (int channel = 0; channel < 3; ++channel) {
			floatPin(kGlowStateCvars[kind][channel], configured && features,
				g_forceCvarSnap.glowState[kind][channel],
				g_forceCvarSnap.glowStateValue[kind][channel], rgb[channel]);
		}
	}
	intPin("r_drawmodeldecals", g_optClientNoModelDecals && features,
		g_forceCvarSnap.modelDecals, g_forceCvarSnap.modelDecalsValue, 0);
	intPin("mat_colorcorrection", g_optClientDisableColorCorrection && features,
		g_forceCvarSnap.colorCorrection, g_forceCvarSnap.colorCorrectionValue, 0);
	intPin("mat_colcorrection_disableentities",
		g_optClientDisableColorCorrectionEntities && features,
		g_forceCvarSnap.colorCorrectionEntities,
		g_forceCvarSnap.colorCorrectionEntitiesValue, 1);
}

// Pin vanilla director_show_intensity. Chapter change / sv_cheats 0 restores CHEAT
// cvars. Same idea as the spread ring, but only written on menu toggle or the
// first non-loading map Paint. Does not touch the custom 8-player director HUD.
void ClientUxApplyDirectorHud(bool force) {
	(void)force;
	if (!g_run.load(std::memory_order_relaxed) || !g_cvar) return;
	static bool s_pinned = false;
	static bool s_haveSnap = false;
	static float s_snap = 0.f;
	static bool s_missingLogged = false;
	static bool s_onLogged = false;
	const bool on = g_optClientDirectorHud && SkeetoFeaturesOn();
	void* var = CvarFind("director_show_intensity");
	if (!var) {
		if (!s_missingLogged) {
			s_missingLogged = true;
			Log("director hud: director_show_intensity missing");
		}
		return;
	}
	if (!on) {
		if (s_pinned) {
			CvarSetFloatValue("director_show_intensity", s_haveSnap ? s_snap : 0.f);
			s_pinned = false;
			s_haveSnap = false;
			s_onLogged = false;
			Log("director hud: vanilla off (restored %.2f)", s_snap);
		}
		return;
	}
	if (!s_pinned) {
		int n = 0;
		float f = 0.f;
		if (CvarReadPair(var, &n, &f)) {
			s_snap = f;
			s_haveSnap = true;
		}
	}
	int n = 0;
	float f = 0.f;
	if (!CvarReadPair(var, &n, &f) || fabsf(f - 1.f) > 0.001f)
		CvarSetFloatValue("director_show_intensity", 1.f);
	s_pinned = true;
	if (!s_onLogged) {
		s_onLogged = true;
		Log("director hud: vanilla pinned");
	}
}

// Black Mesa View Tilt is consumed by client.dll even though sv_rollangle is
// FCVAR_REPLICATED. Numeric writes use the existing local ConVar poke path; no
// command is sent to a remote server. A 1 Hz readback repairs later replication.
static struct {
	bool applied;
	bool haveRestore;
	float restoreAngle;
	float restoreSpeed;
	DWORD verifyAt;
} g_viewRollState{};

void ClientUxApplyViewRoll(bool force) {
	if (!g_run.load(std::memory_order_relaxed) || !g_cvar) return;
	const bool stableInGame = g_paintInGame.load(std::memory_order_relaxed)
		&& !g_paintLoading.load(std::memory_order_relaxed)
		&& !g_mapEnterGameThreadResetPending.load(std::memory_order_acquire)
		&& !g_hudPostMissionQuiet;
	const bool wanted = stableInGame && g_optLocalViewRoll
		&& g_optLocalViewRollAngle > 0 && SkeetoFeaturesOn();
	if (!wanted && !g_viewRollState.applied)
		return;
	const DWORD now = GetTickCount();
	if (wanted && !force && g_viewRollState.applied
		&& (LONG)(now - g_viewRollState.verifyAt) < 0)
		return;

	void* angleVar = CvarFind("sv_rollangle");
	void* speedVar = CvarFind("sv_rollspeed");
	static bool s_missingLogged = false;
	if (!angleVar || !speedVar) {
		if (!s_missingLogged) {
			s_missingLogged = true;
			Log("view roll: %s missing", !angleVar ? "sv_rollangle" : "sv_rollspeed");
		}
		return;
	}
	s_missingLogged = false;

	float currentAngle = 0.f, currentSpeed = 0.f;
	if (!CvarReadPair(angleVar, nullptr, &currentAngle) || currentAngle != currentAngle) return;
	if (!CvarReadPair(speedVar, nullptr, &currentSpeed) || currentSpeed != currentSpeed) return;

	if (!wanted) {
		if (g_viewRollState.haveRestore) {
			if (fabsf(currentAngle - g_viewRollState.restoreAngle) > 0.001f)
				CvarSetFloatValue("sv_rollangle", g_viewRollState.restoreAngle);
			if (fabsf(currentSpeed - g_viewRollState.restoreSpeed) > 0.001f)
				CvarSetFloatValue("sv_rollspeed", g_viewRollState.restoreSpeed);
		}
		Log("view roll: released (restored angle %.2f speed %.2f)",
			g_viewRollState.haveRestore ? g_viewRollState.restoreAngle : currentAngle,
			g_viewRollState.haveRestore ? g_viewRollState.restoreSpeed : currentSpeed);
		g_viewRollState = {};
		return;
	}

	const float wantedAngle = (float)g_optLocalViewRollAngle;
	const float wantedSpeed = (float)g_optLocalViewRollSpeed;
	// Differing values while owned are fresh server replication. Preserve them
	// before reapplying the local visual preference. A forced call while already
	// owned is a menu change, not replication.
	if (!g_viewRollState.haveRestore) {
		g_viewRollState.restoreAngle = currentAngle;
		g_viewRollState.restoreSpeed = currentSpeed;
		g_viewRollState.haveRestore = true;
	} else if (!force) {
		if (fabsf(currentAngle - wantedAngle) > 0.001f)
			g_viewRollState.restoreAngle = currentAngle;
		if (fabsf(currentSpeed - wantedSpeed) > 0.001f)
			g_viewRollState.restoreSpeed = currentSpeed;
	}
	if (fabsf(currentAngle - wantedAngle) > 0.001f)
		CvarSetFloatValue("sv_rollangle", wantedAngle);
	if (fabsf(currentSpeed - wantedSpeed) > 0.001f)
		CvarSetFloatValue("sv_rollspeed", wantedSpeed);
	g_viewRollState.applied = true;
	g_viewRollState.verifyAt = now + 1000u;
}

void ClientUxViewRollPump() {
	if (!g_optLocalViewRoll && !g_viewRollState.applied)
		return;
	ClientUxApplyViewRoll(false);
}
