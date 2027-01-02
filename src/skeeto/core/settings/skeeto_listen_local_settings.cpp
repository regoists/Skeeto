#include "settings/skeeto_listen_local_settings.h"

#include "bus/skeeto_host.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "clientux/listen/skeeto_listen_slots_policy.h"
#include "clientux/listen/skeeto_listen_director.h"
#include "settings/skeeto_settings_registry.h"
#include "bus/helpers/skeeto_surf_helpers.h"

#include <cstdio>
#include <cstring>

bool g_optNecolaAutoload = true;

int g_optLocalTick = 0;
int g_optLocalNb = 0;
bool g_optLocalAllow0Lerp = false;
int g_optLocalLerp = -1;
bool g_optLocalIdleSolo = false;
bool g_optLocalIdleNoDelay = false;
bool g_optLocalNoDamageSlow = false;
int g_optLocalAa = 10;
bool g_optLocalCharChange = false;
bool g_optLocalBug = false;
bool g_optLocalBugBox = true;
bool g_optLocalDirector = false;
bool g_optLocalNoFall = false;
bool g_optLocalMeleeScriptTiming = false;
bool g_optLocalPausable = false;
bool g_optLocalBlockSmoker = false;
bool g_optLocalExpandedSlots = false;
int g_optLocalSlotCapacity = listen_slots::kDefaultExpandedCapacity;

bool g_localDirectorAbs = false;
int g_localDirectorAlign = 1;
int g_localDirectorOffX = 18;
int g_localDirectorOffY = 72;
int g_localDirectorFont = 18;
int g_localDirectorScale = 100;

bool g_optLocalViewRoll = false;
int g_optLocalViewRollAngle = 4;
int g_optLocalViewRollSpeed = 200;

bool g_optLocalDebugNoise = false;
bool g_optLocalDebugSpawnAreas = false;
bool g_optLocalDebugHitboxes = false;
int g_optLocalDebugFootsteps = 0;
bool g_optLocalDebugInferno = false;
bool g_optLocalDebugChainsaw = false;
bool g_optLocalDebugShowSwings = false;
bool g_optLocalDebugExplosiveRadius = false;
bool g_optLocalDebugTongue = false;
bool g_optLocalDebugTankRock = false;
bool g_optLocalDebugVomit = false;

void ClampLocalViewRollAngle() {
	if (g_optLocalViewRollAngle < 0) g_optLocalViewRollAngle = 0;
	if (g_optLocalViewRollAngle > 12) g_optLocalViewRollAngle = 12;
}

void ClampLocalViewRollSpeed() {
	if (g_optLocalViewRollSpeed < 0) g_optLocalViewRollSpeed = 0;
	if (g_optLocalViewRollSpeed > 500) g_optLocalViewRollSpeed = 500;
}

int ListenCycleTick(int cur) {
	if (cur == 0) return 30;
	if (cur == 30) return 60;
	if (cur == 60) return 100;
	if (cur == 100) return 128;
	return 0;
}

int ListenCycleLerp(int cur) {
	static const int kMs[] = {-1, 0, 24, 40, 60, 100};
	int idx = 0;
	for (int i = 0; i < 6; ++i) {
		if (kMs[i] == cur) { idx = i; break; }
	}
	return kMs[(idx + 1) % 6];
}

int ListenCycleAa(int cur) {
	if (cur == 10) return 100;
	if (cur == 100) return 400;
	if (cur == 400) return 1000;
	return 10;
}

void LocalDirectorResetPos() {
	g_localDirectorAbs = false;
	g_localDirectorAlign = 1;
	g_localDirectorOffX = 18;
	g_localDirectorOffY = 72;
}

void ClampLocalDirectorHud() {
	ClampHud6(&g_localDirectorAlign, &g_localDirectorOffX, &g_localDirectorOffY,
		&g_localDirectorFont, g_localDirectorAbs);
	g_localDirectorScale = HudClampScale(g_localDirectorScale);
}

void ClampListenOpts() {
	if (g_optLocalTick != 0 && g_optLocalTick != 30 && g_optLocalTick != 60
		&& g_optLocalTick != 100 && g_optLocalTick != 128)
		g_optLocalTick = 0;
	if (g_optLocalNb < 0) g_optLocalNb = 0;
	if (g_optLocalNb > 3) g_optLocalNb = 3;
	if (g_optLocalLerp != -1 && g_optLocalLerp != 0 && g_optLocalLerp != 24
		&& g_optLocalLerp != 40 && g_optLocalLerp != 60 && g_optLocalLerp != 100)
		g_optLocalLerp = -1;
	if (g_optLocalAa != 10 && g_optLocalAa != 100 && g_optLocalAa != 400 && g_optLocalAa != 1000)
		g_optLocalAa = 10;
	ClampLocalViewRollAngle();
	ClampLocalViewRollSpeed();
	ClampLocalDirectorHud();
}

static const SkeetoSettingsField kListenLocalFields[] = {
	SkeetoField("local_tick", g_optLocalTick),
	SkeetoField("local_nb", g_optLocalNb),
	SkeetoField("local_allow0lerp", g_optLocalAllow0Lerp).Flag(),
	SkeetoField("local_lerp", g_optLocalLerp),
	SkeetoField("local_idle_solo", g_optLocalIdleSolo),
	SkeetoField("local_idle_nodelay", g_optLocalIdleNoDelay),
	SkeetoField("local_no_damage_slow", g_optLocalNoDamageSlow),
	SkeetoField("local_aa", g_optLocalAa),
	SkeetoField("local_char_change", g_optLocalCharChange).Flag(),
	SkeetoField("local_bug", g_optLocalBug),
	SkeetoField("local_bug_box", g_optLocalBugBox),
	SkeetoField("local_director", g_optLocalDirector),
	SkeetoField("local_nofall", g_optLocalNoFall),
	SkeetoField("local_melee_script_timing", g_optLocalMeleeScriptTiming),
	SkeetoField("local_pausable", g_optLocalPausable),
	SkeetoField("local_block_smoker", g_optLocalBlockSmoker),
	SkeetoField("local_slots31", g_optLocalExpandedSlots),
	SkeetoField("local_slot_capacity", g_optLocalSlotCapacity).Normalize(&listen_slots::NormalizeExpandedCapacity),
	SkeetoField("local_director_abs", g_localDirectorAbs),
	SkeetoField("local_director_align", g_localDirectorAlign),
	SkeetoField("local_director_offset_x", g_localDirectorOffX),
	SkeetoField("local_director_offset_y", g_localDirectorOffY),
	SkeetoField("local_director_font", g_localDirectorFont),
	SkeetoField("local_director_scale", g_localDirectorScale),
	SkeetoField("local_view_roll", g_optLocalViewRoll),
	SkeetoField("local_view_roll_angle", g_optLocalViewRollAngle).Clamp(0, 12),
	SkeetoField("local_view_roll_speed", g_optLocalViewRollSpeed).Clamp(0, 500),
	SkeetoField("necola_autoload", g_optNecolaAutoload),
	SkeetoField("local_debug_noise", g_optLocalDebugNoise),
	SkeetoField("local_debug_spawn_areas", g_optLocalDebugSpawnAreas),
	SkeetoField("local_debug_hitboxes", g_optLocalDebugHitboxes),
	SkeetoField("local_debug_footsteps", g_optLocalDebugFootsteps).Clamp(0, 3),
	SkeetoField("local_debug_inferno", g_optLocalDebugInferno),
	SkeetoField("local_debug_chainsaw", g_optLocalDebugChainsaw),
	SkeetoField("local_debug_show_swings", g_optLocalDebugShowSwings),
	SkeetoField("local_debug_explosive_radius", g_optLocalDebugExplosiveRadius),
	SkeetoField("local_debug_tongue", g_optLocalDebugTongue),
	SkeetoField("local_debug_tank_rock", g_optLocalDebugTankRock),
	SkeetoField("local_debug_vomit", g_optLocalDebugVomit),
	SkeetoField("client_view_roll", g_optLocalViewRoll).Alias(),
};

static void ListenLocalSettingsReset() {
	ListenLocalSettingsResetHooks();
}

struct ListenLocalSettingsReg {
	ListenLocalSettingsReg() {
		SkeetoSettingsRegisterFields("listen_local", kListenLocalFields, nullptr, &ListenLocalSettingsReset);
	}
};
static ListenLocalSettingsReg g_listenLocalSettingsReg;
