#include "settings/skeeto_hud_gate_settings.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

HudSuite g_hudSuite = HudSuite::Off;
HudSuiteOptions g_hudSuiteOptions[int(HudSuite::Count)];
namespace {
// Persisted key prefix per suite, in save order. The original seven-bit mask
// had no broadcast preference, so SIGNAL keeps it in a separate key to keep the
// previously always-on toast for existing masks.
struct SuiteKeys { HudSuite suite; const char* key; bool separateAnnouncement; };
constexpr SuiteKeys kSuiteKeys[] = {
	{HudSuite::Signal,"hud_signal",true},
	{HudSuite::DeadPrint,"hud_dead_print",false},
	{HudSuite::Orbit,"hud_orbit",false},
	{HudSuite::Koi,"hud_koi",false},
};
static_assert(_countof(kSuiteKeys) == int(HudSuite::Count)-1);
}
static constexpr int kAnnouncement = 1 << HudPartAnnouncement;
static constexpr int kReticle = 1 << HudPartReticle;
static constexpr int kSelfOnly = 1 << HudPartSelfOnly;
int g_hudNudgeStep = 1;
bool g_optHudResolutionScale = false;
bool g_optHudSteamAvatars = false;
bool g_optStockHudSteamAvatars = false;

bool HudCustomHidden() {
	return g_optHideAllCustomHud || g_optPauseSampling;
}

void HudGateSettingsResetDefaults() {
	g_hudSuite = HudSuite::Off;
	for (auto& options : g_hudSuiteOptions) options = {};
	g_hudNudgeStep = 1;
	g_optHudResolutionScale = false;
	g_optHudSteamAvatars = false;
	g_optStockHudSteamAvatars = false;
	g_optHideAllCustomHud = false;
	g_optPauseSampling = false;
	g_hudResolutionScalePct = 100;
	g_hudResolutionScaleRawPct = 100;
}

void HudGateSettingsLoadBegin() {}

static void HudGateSettingsSave(FILE* f) {
	if (!f) return;
	for (const auto& k : kSuiteKeys) {
		const int mask = HudSuiteMask(k.suite);
		fprintf(f,"%s=%d\n%s_parts=%d\n",k.key,g_hudSuite == k.suite ? 1 : 0,
			k.key,mask & kHudSuitePartsAll & ~(k.separateAnnouncement ? kAnnouncement : 0));
		if (k.separateAnnouncement) fprintf(f,"%s_announcement=%d\n",k.key,(mask & kAnnouncement) != 0);
		fprintf(f,"%s_self_only=%d\n%s_crosshair=%d\n",k.key,(mask & kSelfOnly) != 0,k.key,(mask & kReticle) != 0);
	}
	fprintf(f,
		"hud_nudge_step=%d\n"
		"hud_resolution_scale=%d\n"
		"hud_steam_avatars=%d\n"
		"hud_stock_steam_avatars=%d\n"
		"hud_hide_all_custom=%d\n"
		"hud_pause_sampling=%d\n",
		g_hudNudgeStep,
		g_optHudResolutionScale ? 1 : 0,
		g_optHudSteamAvatars ? 1 : 0,
		g_optStockHudSteamAvatars ? 1 : 0,
		g_optHideAllCustomHud ? 1 : 0,
		g_optPauseSampling ? 1 : 0);
	for (const auto& k : kSuiteKeys)
		fprintf(f,"%s_si_count=%d\n%s_mission=%d\n",k.key,HudSuiteSiCountFlag(k.suite) ? 1 : 0,
			k.key,HudSuiteMissionFlag(k.suite) ? 1 : 0);
}

// True when key is one of this suite's settings.
static bool HudSuiteSettingsLoad(const SuiteKeys& k, const char* suffix, const char* value) {
	int v = 0;
	const auto parsed = [&] { return sscanf(value, "%d", &v) == 1; };
	auto& options = HudSuiteOption(k.suite);
	const auto toggle = [&](int bit) { options.mask = (options.mask & ~bit) | (v ? bit : 0); };
	if (!*suffix) {
		if (parsed()) {
			if (v) g_hudSuite = k.suite;
			else if (g_hudSuite == k.suite) g_hudSuite = HudSuite::Off;
		}
	} else if (!_stricmp(suffix, "_self_only")) {
		if (parsed()) toggle(kSelfOnly);
	} else if (!_stricmp(suffix, "_crosshair")) {
		if (parsed()) toggle(kReticle);
	} else if (!_stricmp(suffix, "_parts")) {
		const int kept = k.separateAnnouncement ? kAnnouncement : 0;
		if (parsed()) options.mask = (options.mask & (kept | ~kHudSuitePartsAll)) | (v & kHudSuitePartsAll & ~kept);
	} else if (k.separateAnnouncement && !_stricmp(suffix, "_announcement")) {
		if (parsed()) toggle(kAnnouncement);
	} else if (!_stricmp(suffix, "_si_count")) {
		if (parsed()) options.siCount = v != 0;
	} else if (!_stricmp(suffix, "_mission")) {
		if (parsed()) options.mission = v != 0;
	} else return false;
	return true;
}

static void HudGateSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	for (const auto& k : kSuiteKeys) {
		const size_t length = strlen(k.key);
		if (!_strnicmp(key, k.key, length) && HudSuiteSettingsLoad(k, key+length, value)) return;
	}
	int v = 0;
	if (!_stricmp(key, "hud_nudge_step") && sscanf(value, "%d", &v) == 1)
		g_hudNudgeStep = v < 1 ? 1 : v > kHudNudgeMax ? kHudNudgeMax : v;
	else if (!_stricmp(key, "hud_resolution_scale") && sscanf(value, "%d", &v) == 1)
		g_optHudResolutionScale = v != 0;
	else if (!_stricmp(key, "hud_steam_avatars") && sscanf(value, "%d", &v) == 1)
		g_optHudSteamAvatars = v != 0;
	else if (!_stricmp(key, "hud_stock_steam_avatars") && sscanf(value, "%d", &v) == 1)
		g_optStockHudSteamAvatars = v != 0;
	else if (!_stricmp(key, "hud_hide_all_custom") && sscanf(value, "%d", &v) == 1)
		g_optHideAllCustomHud = v != 0;
	else if (!_stricmp(key, "hud_pause_sampling") && sscanf(value, "%d", &v) == 1)
		g_optPauseSampling = v != 0;
	// Shared switches written before per-suite options existed.
	else if (!_stricmp(key, "hud_suite_si_count") && sscanf(value, "%d", &v) == 1)
		for (auto& options : g_hudSuiteOptions) options.siCount = v != 0;
	else if (!_stricmp(key, "hud_suite_mission") && sscanf(value, "%d", &v) == 1)
		for (auto& options : g_hudSuiteOptions) options.mission = v != 0;
}

struct HudGateSettingsReg {
	HudGateSettingsReg() {
		SkeetoSettingsRegister({ "hud_gate", &HudGateSettingsSave, &HudGateSettingsLoad, &HudGateSettingsResetDefaults });
	}
};
static HudGateSettingsReg g_hudGateSettingsReg;
