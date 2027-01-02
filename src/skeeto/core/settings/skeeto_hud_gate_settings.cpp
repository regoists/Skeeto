#include "settings/skeeto_hud_gate_settings.h"
#include "settings/skeeto_hud_visibility.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>
#include <iterator>

static HudVisibility s_visibility;
const HudVisibility& g_hudVisibility = s_visibility;

void HudGateSet(HudGate gate, bool on) {
	switch (gate) {
	case HudGate::HideCustom: s_visibility.hideCustom = on; break;
	case HudGate::PauseSampling: s_visibility.pauseSampling = on; break;
	}
}

static HudSuiteSettings s_suites;
const HudSuiteSettings& g_hudSuites = s_suites;

void HudSuiteToggle(HudSuite suite, HudSuitePart part) {
	auto& options = s_suites.profiles[int(suite)];
	switch (part) {
	case HudPartMaster:
		s_suites.active = s_suites.active == suite ? HudSuite::Off : suite;
		break;
	case HudPartSiCount: options.siCount = !options.siCount; break;
	case HudPartMission: options.mission = !options.mission; break;
	default: options.mask ^= 1 << part; break;
	}
}

namespace {
// Persisted key prefix per suite, in save order. The original seven-bit mask
// had no broadcast preference, so SIGNAL keeps it in a separate key to keep the
// previously always-on toast for existing masks.
struct SuiteKeys { HudSuite suite; const char* key; bool separateAnnouncement; };
constexpr SuiteKeys kSuiteKeys[] = {
#define SKEETO_HUD_SUITE(id, stem) {HudSuite::id, "hud_" #stem, HudSuite::id == HudSuite::Signal},
#include "hud/suites/skeeto_hud_suite_list.inl"
#undef SKEETO_HUD_SUITE
};
static_assert(std::size(kSuiteKeys) == int(HudSuite::Count)-1);
}
static constexpr int kAnnouncement = 1 << HudPartAnnouncement;
// Each independent component owns one key outside the original *_parts mask.
// Save, load and ownership enumeration all consume the same list.
static constexpr struct { const char* suffix; int bit; } kPartKeys[] = {
	{"_self_only", 1 << HudPartSelfOnly},
	{"_crosshair", 1 << HudPartReticle},
	{"_voice", 1 << HudPartVoice},
	{"_interaction", 1 << HudPartInteraction},
	{"_world_interaction", 1 << HudPartWorldInteraction},
};
int g_hudNudgeStep = 1;
bool g_optHudResolutionScale = false;
bool g_optHudSteamAvatars = false;
bool g_optStockHudSteamAvatars = false;

bool HudCustomHidden() {
	return g_hudVisibility.hideCustom || g_hudVisibility.pauseSampling;
}

static void HudGateSettingsResetDefaults() {
	s_suites = {};
}

static void HudGateSuiteSave(SkeetoSettingsSnapshot& out) {
	for (const auto& k : kSuiteKeys) {
		const int mask = s_suites.profiles[int(k.suite)].mask;
		out.Print("%s=%d\n%s_parts=%d\n",k.key,s_suites.active == k.suite ? 1 : 0,
			k.key,mask & kHudSuitePartsAll & ~(k.separateAnnouncement ? kAnnouncement : 0));
		if (k.separateAnnouncement) out.Print("%s_announcement=%d\n",k.key,(mask & kAnnouncement) != 0);
		for (const auto& part : kPartKeys)
			out.Print("%s%s=%d\n",k.key,part.suffix,(mask & part.bit) != 0);
	}
}

static void HudGateSuiteFlagSave(SkeetoSettingsSnapshot& out) {
	for (const auto& k : kSuiteKeys)
		out.Print("%s_si_count=%d\n%s_mission=%d\n",k.key,s_suites.profiles[int(k.suite)].siCount ? 1 : 0,
			k.key,s_suites.profiles[int(k.suite)].mission ? 1 : 0);
}

static const SkeetoSettingsField kHudGateFields[] = {
	SkeetoCustomLines(&HudGateSuiteSave),
	SkeetoField("hud_nudge_step", g_hudNudgeStep).Clamp(1, kHudNudgeMax),
	SkeetoField("hud_resolution_scale", g_optHudResolutionScale),
	SkeetoField("hud_steam_avatars", g_optHudSteamAvatars),
	SkeetoField("hud_stock_steam_avatars", g_optStockHudSteamAvatars),
	SkeetoField("hud_hide_all_custom", s_visibility.hideCustom),
	SkeetoField("hud_pause_sampling", s_visibility.pauseSampling),
	SkeetoCustomLines(&HudGateSuiteFlagSave),
};

// True when key is one of this suite's settings.
static bool HudSuiteSettingsLoad(const SuiteKeys& k, const char* suffix, const char* value) {
	int v = 0;
	const auto parsed = [&] { return sscanf(value, "%d", &v) == 1; };
	auto& options = s_suites.profiles[int(k.suite)];
	const auto toggle = [&](int bit) { options.mask = (options.mask & ~bit) | (v ? bit : 0); };
	if (!*suffix) {
		if (parsed()) {
			if (v) s_suites.active = k.suite;
			else if (s_suites.active == k.suite) s_suites.active = HudSuite::Off;
		}
	} else if (!_stricmp(suffix, "_parts")) {
		const int kept = k.separateAnnouncement ? kAnnouncement : 0;
		if (parsed()) options.mask = (options.mask & (kept | ~kHudSuitePartsAll)) | (v & kHudSuitePartsAll & ~kept);
	} else if (k.separateAnnouncement && !_stricmp(suffix, "_announcement")) {
		if (parsed()) toggle(kAnnouncement);
	} else if (!_stricmp(suffix, "_si_count")) {
		if (parsed()) options.siCount = v != 0;
	} else if (!_stricmp(suffix, "_mission")) {
		if (parsed()) options.mission = v != 0;
	} else {
		for (const auto& part : kPartKeys) {
			if (_stricmp(suffix, part.suffix)) continue;
			if (parsed()) toggle(part.bit);
			return true;
		}
		return false;
	}
	return true;
}

static void HudGateSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	for (const auto& k : kSuiteKeys) {
		const size_t length = strlen(k.key);
		if (!_strnicmp(key, k.key, length) && HudSuiteSettingsLoad(k, key+length, value)) return;
	}
	int v = 0;
	// Shared switches written before per-suite options existed.
	if (!_stricmp(key, "hud_suite_si_count") && sscanf(value, "%d", &v) == 1)
		for (auto& options : s_suites.profiles) options.siCount = v != 0;
	else if (!_stricmp(key, "hud_suite_mission") && sscanf(value, "%d", &v) == 1)
		for (auto& options : s_suites.profiles) options.mission = v != 0;
}

static void HudGateClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	static const char* const suffixes[] = {
		"", "_parts", "_si_count", "_mission", "_announcement"
	};
	char key[48]{};
	for (const auto& suite : kSuiteKeys) {
		for (const auto& part : kPartKeys) {
			snprintf(key, sizeof(key), "%s%s", suite.key, part.suffix);
			visit(ctx, key);
		}
		for (const char* suffix : suffixes) {
			if (suffix[0] && !strcmp(suffix, "_announcement") && !suite.separateAnnouncement) continue;
			snprintf(key, sizeof(key), "%s%s", suite.key, suffix);
			visit(ctx, key);
		}
	}
	visit(ctx, "hud_suite_si_count");
	visit(ctx, "hud_suite_mission");
}

struct HudGateSettingsReg {
	HudGateSettingsReg() {
		SkeetoSettingsRegisterFields("hud_gate", kHudGateFields, &HudGateSettingsLoad, &HudGateSettingsResetDefaults, false, &HudGateClaims);
	}
};
static HudGateSettingsReg g_hudGateSettingsReg;
