#include "settings/skeeto_client_visual_settings.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "clientux/system/skeeto_spotlight.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "shared/skeeto_bounded_step.h"
#include "shared/skeeto_runtime.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "clientux/combat/skeeto_si_health.h"

#include "settings/skeeto_settings_registry.h"
#include "clientux/system/skeeto_bot_names.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

const int kDmgNumSizeVals[kDmgNumSizeN] = { 16, 20, 24, 28, 32, 36 };
int g_optClientDmgNumSize = 24;
DmgNumMotion g_dmgNumMotion = DmgNumMotion::Scatter;
int g_optClientDmgCritThresh = 3;
int g_optClientDmgCritThresh2 = 2;

bool g_optClientDirectorHud = false;
bool g_optClientForceFog = false;
bool g_optClientForceFarZ = false;
bool g_optClientForceMeleeSwing = false;
bool g_optClientForceFlashlight = false;
bool g_optClientDisableWeather = false;
bool g_optClientFullbright = false;
SceneViewSettings g_sceneView;
bool g_optClientNoGroundCorpses = false;
static bool s_noModelDecals = false;
const bool& g_optClientNoModelDecals = s_noModelDecals;
bool g_optClientDisableColorCorrection = false;
bool g_optClientDisableColorCorrectionEntities = false;
bool g_optClientDisableFirstPersonTracers = false;

static constexpr int kDmgCritThreshVals[kDmgCritThreshN] = { 0, 50, 80, 100, 150, 200 };
static constexpr int kDmgCritThresh2Vals[kDmgCritThresh2N] = { 100, 150, 200, 250, 300, 400, 500 };

int ClientDmgNumFontPx() {
	int v = g_optClientDmgNumSize;
	int best = kDmgNumSizeVals[2];
	int bestDelta = 1000;
	for (int i = 0; i < kDmgNumSizeN; ++i) {
		const int d = v < kDmgNumSizeVals[i] ? kDmgNumSizeVals[i] - v : v - kDmgNumSizeVals[i];
		if (d < bestDelta) { bestDelta = d; best = kDmgNumSizeVals[i]; }
	}
	return best;
}

int ClientDmgNumCritFontPx() {
	const int base = ClientDmgNumFontPx();
	int px = (base * 34 + 12) / 24;
	if (px < base + 4) px = base + 4;
	if (px > 64) px = 64;
	return px;
}

int ClientDmgCritThreshValue() {
	int i = g_optClientDmgCritThresh;
	if (i < 0) i = 0;
	if (i >= kDmgCritThreshN) i = kDmgCritThreshN - 1;
	return kDmgCritThreshVals[i];
}

int ClientDmgCritThresh2Value() {
	int i = g_optClientDmgCritThresh2;
	if (i < 0) i = 0;
	if (i >= kDmgCritThresh2N) i = kDmgCritThresh2N - 1;
	const int first = ClientDmgCritThreshValue();
	return kDmgCritThresh2Vals[i] < first ? first : kDmgCritThresh2Vals[i];
}

void ClientVisualSettingsClampDmgCrit() {
	if (g_optClientDmgCritThresh < 0) g_optClientDmgCritThresh = 0;
	if (g_optClientDmgCritThresh >= kDmgCritThreshN) g_optClientDmgCritThresh = kDmgCritThreshN - 1;
	if (g_optClientDmgCritThresh2 < 0) g_optClientDmgCritThresh2 = 0;
	if (g_optClientDmgCritThresh2 >= kDmgCritThresh2N) g_optClientDmgCritThresh2 = kDmgCritThresh2N - 1;
	while (g_optClientDmgCritThresh2 < kDmgCritThresh2N - 1
		&& kDmgCritThresh2Vals[g_optClientDmgCritThresh2] < ClientDmgCritThreshValue())
		++g_optClientDmgCritThresh2;
}

int ClientDmgCritTier(int damage) {
	const int first = ClientDmgCritThreshValue();
	if (first <= 0 || damage < first) return 0;
	return damage > ClientDmgCritThresh2Value() ? 2 : 1;
}

bool ClientDmgNumCycleSize(int dir) {
	const int cur = ClientDmgNumFontPx();
	int idx = 0;
	for (int i = 0; i < kDmgNumSizeN; ++i)
		if (kDmgNumSizeVals[i] == cur) { idx = i; break; }
	const int next = idx + (dir >= 0 ? 1 : -1);
	if (next < 0 || next >= kDmgNumSizeN) return false;
	g_optClientDmgNumSize = kDmgNumSizeVals[next];
	ClientDmgNumOnSizeChanged();
	return true;
}

static bool g_clientVisualDirectorHudLoaded = false;

void ClientToggleNoModelDecals() {
	s_noModelDecals = !s_noModelDecals;
	ClientUxApplyForceCvars(true);
}

void ClientVisualSettingsLoadBegin() {
	g_clientVisualDirectorHudLoaded = false;
}

static int ClientVisualNormalizeDmgNumSize(int v) {
	int best = kDmgNumSizeVals[2];
	int bestDelta = 1000;
	for (int i = 0; i < kDmgNumSizeN; ++i) {
		const int d = v < kDmgNumSizeVals[i] ? kDmgNumSizeVals[i] - v : v - kDmgNumSizeVals[i];
		if (d < bestDelta) { bestDelta = d; best = kDmgNumSizeVals[i]; }
	}
	return best;
}

static void ClientVisualCritClampSave(SkeetoSettingsSnapshot&) {
	ClientVisualSettingsClampDmgCrit();
}

// First occurrence wins, unlike every other key.
static void ClientVisualDirectorSave(SkeetoSettingsSnapshot& out) {
	out.Print("client_director_hud=%d\n", g_optClientDirectorHud ? 1 : 0);
}

static SpotlightSettings s_spotlight;
const SpotlightSettings& g_spotlight = s_spotlight;

void SpotlightVisionToggle() {
	s_spotlight.enabled = !s_spotlight.enabled;
	if (s_spotlight.enabled) Log("Spotlight enabled");
	else SpotlightVisionDestroy();
	SaveSettings();
}

void SpotlightVisionSelect(SpotlightControl control) {
	s_spotlight.selected = control;
}

void SpotlightVisionApply(SpotlightBeam beam) {
	s_spotlight.beam = beam;
	SaveSettings();
}

void SpotlightVisionApplyColor(SpotlightColor color) {
	s_spotlight.beam.color = color;
	SaveSettings();
}

void SpotlightVisionAdjustSelected(int delta) {
	if (!delta) return;
	SpotlightBeam beam = s_spotlight.beam;
	const int step = delta > 0 ? 1 : -1;
	const int colorStep = step * 5;
	switch (s_spotlight.selected) {
	case SpotlightControl::Brightness:
		beam.brightnessPct = ClampAdd(beam.brightnessPct, step * kSpotlightBrightnessStep,
			kSpotlightBrightnessMin, kSpotlightBrightnessMax);
		break;
	case SpotlightControl::Radius:
		beam.radius = ClampAdd(beam.radius, step * kSpotlightRadiusStep, kSpotlightRadiusMin, kSpotlightRadiusMax);
		break;
	case SpotlightControl::Red:   beam.color.r = ClampAdd(beam.color.r, colorStep, 0, 255); break;
	case SpotlightControl::Green: beam.color.g = ClampAdd(beam.color.g, colorStep, 0, 255); break;
	case SpotlightControl::Blue:  beam.color.b = ClampAdd(beam.color.b, colorStep, 0, 255); break;
	}
	SpotlightVisionApply(beam);
}

static void ClientVisualSpotlightColorSave(SkeetoSettingsSnapshot& out) {
	const SpotlightColor c = s_spotlight.beam.color;
	out.Print("client_spotlight_color=%d,%d,%d\n", c.r, c.g, c.b);
}

static void ClientVisualBotNamesSave(SkeetoSettingsSnapshot& out) {
	for (int i = 0; i < kBotNameCount; ++i) {
		char utf8[96]{};
		BotNameToUtf8(i, utf8, (int)sizeof(utf8));
		out.Print("client_bot_name_%s=%s\n", kBotNameDefs[i].setting, utf8);
	}
}

static const SkeetoSettingsField kClientVisualFields[] = {
	SkeetoField("scene_steady", g_sceneView.steady).Flag(),
	SkeetoField("flash_launcher", g_sceneView.flash[0]).Clamp(0, 100),
	SkeetoField("flash_pipe", g_sceneView.flash[1]).Clamp(0, 100),
	SkeetoField("flash_propane", g_sceneView.flash[2]).Clamp(0, 100),
	SkeetoField("flash_oxygen", g_sceneView.flash[3]).Clamp(0, 100),
	SkeetoField("flash_barrel", g_sceneView.flash[4]).Clamp(0, 100),
	SkeetoField("flash_gas", g_sceneView.flash[5]).Clamp(0, 100),
	SkeetoCustomLines(&ClientVisualCritClampSave),
	SkeetoField("client_infected_hp", g_optClientInfectedHp),
	SkeetoField("client_infected_hp_compact", g_optClientInfectedHpCompact),
	SkeetoField("client_dmg_num", g_optClientDmgNum),
	SkeetoField("client_dmg_num_size", g_optClientDmgNumSize).Normalize(&ClientVisualNormalizeDmgNumSize, true),
	SkeetoField("client_dmg_num_motion", g_dmgNumMotion).Reject(0, static_cast<int>(DmgNumMotion::Count) - 1),
	SkeetoField("client_dmg_crit_thresh", g_optClientDmgCritThresh).Clamp(0, kDmgCritThreshN - 1),
	SkeetoField("client_dmg_crit_thresh2", g_optClientDmgCritThresh2).Clamp(0, kDmgCritThresh2N - 1),
	SkeetoCustomLines(&ClientVisualDirectorSave),
	SkeetoField("client_force_fog", g_optClientForceFog),
	SkeetoField("client_force_farz", g_optClientForceFarZ),
	SkeetoField("client_force_melee_swing", g_optClientForceMeleeSwing),
	SkeetoField("client_force_flashlight", g_optClientForceFlashlight),
	SkeetoField("client_no_model_decals", s_noModelDecals),
	SkeetoField("client_disable_colorcorrection", g_optClientDisableColorCorrection),
	SkeetoField("client_disable_colorcorrection_entities", g_optClientDisableColorCorrectionEntities),
	SkeetoField("client_spotlight_vision", s_spotlight.enabled),
	SkeetoField("client_spotlight_brightness", s_spotlight.beam.brightnessPct).Clamp(kSpotlightBrightnessMin, kSpotlightBrightnessMax),
	SkeetoField("client_spotlight_radius", s_spotlight.beam.radius).Clamp(kSpotlightRadiusMin, kSpotlightRadiusMax),
	SkeetoCustomLines(&ClientVisualSpotlightColorSave),
	SkeetoField("client_bot_names", g_optClientBotNames),
	SkeetoCustomLines(&ClientVisualBotNamesSave),
	SkeetoField("client_no_ground_corpses", g_optClientNoGroundCorpses),
	SkeetoField("client_disable_firstperson_tracers", g_optClientDisableFirstPersonTracers),
	SkeetoField("client_disable_weather", g_optClientDisableWeather),
	SkeetoField("client_fullbright", g_optClientFullbright),
	SkeetoField("local_infected_hp", g_optClientInfectedHp).Alias(),
};

static void ClientVisualSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "client_director_hud")) {
		if (sscanf(value, "%d", &v) == 1 && !g_clientVisualDirectorHudLoaded) {
			g_clientVisualDirectorHudLoaded = true;
			g_optClientDirectorHud = v != 0;
		}
		return;
	}
	if (!_stricmp(key, "client_spotlight_color")) {
		int r = 0, g = 0, b = 0;
		if (sscanf(value, "%d,%d,%d", &r, &g, &b) == 3) {
			s_spotlight.beam.color = {std::clamp(r, 0, 255), std::clamp(g, 0, 255), std::clamp(b, 0, 255)};
		}
		return;
	}
	for (int i = 0; i < kBotNameCount; ++i) {
		char prefix[48]{};
		snprintf(prefix, sizeof(prefix), "client_bot_name_%s", kBotNameDefs[i].setting);
		if (!_stricmp(key, prefix)) {
			BotNameLoadUtf8Value(i, value);
			return;
		}
	}
}

static void ClientVisualSettingsReset() {
	g_sceneView = {};
	BotNameResetSettings();
	g_optClientDirectorHud = false;
	s_spotlight.beam.color = kSpotlightNatural;
	s_spotlight.selected = SpotlightControl::Brightness;
}

static void ClientVisualClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	visit(ctx, "client_director_hud");
	visit(ctx, "client_spotlight_color");
	char key[48]{};
	for (int i = 0; i < kBotNameCount; ++i) {
		snprintf(key, sizeof(key), "client_bot_name_%s", kBotNameDefs[i].setting);
		visit(ctx, key);
	}
}

struct ClientVisualSettingsReg {
	ClientVisualSettingsReg() {
		SkeetoSettingsRegisterFields("client_visual", kClientVisualFields, &ClientVisualSettingsLoad, &ClientVisualSettingsReset, false, &ClientVisualClaims);
	}
};
static ClientVisualSettingsReg g_clientVisualSettingsReg;
