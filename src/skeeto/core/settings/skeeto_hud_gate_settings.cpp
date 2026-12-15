#include "settings/skeeto_hud_gate_settings.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

bool g_optSignalHud = false;
int g_hudNudgeStep = 1;
bool g_optHudResolutionScale = false;
bool g_optHudSteamAvatars = false;
bool g_optStockHudSteamAvatars = false;

bool HudCustomHidden() {
	return g_optHideAllCustomHud || g_optPauseSampling;
}

void HudGateSettingsResetDefaults() {
	g_optSignalHud = false;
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
	fprintf(f,
		"hud_signal=%d\n"
		"hud_nudge_step=%d\n"
		"hud_resolution_scale=%d\n"
		"hud_steam_avatars=%d\n"
		"hud_stock_steam_avatars=%d\n"
		"hud_hide_all_custom=%d\n"
		"hud_pause_sampling=%d\n",
		g_optSignalHud ? 1 : 0,
		g_hudNudgeStep,
		g_optHudResolutionScale ? 1 : 0,
		g_optHudSteamAvatars ? 1 : 0,
		g_optStockHudSteamAvatars ? 1 : 0,
		g_optHideAllCustomHud ? 1 : 0,
		g_optPauseSampling ? 1 : 0);
}

static void HudGateSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_stricmp(key, "hud_signal") && sscanf(value, "%d", &v) == 1)
		g_optSignalHud = v != 0;
	else if (!_stricmp(key, "hud_nudge_step") && sscanf(value, "%d", &v) == 1)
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
}

struct HudGateSettingsReg {
	HudGateSettingsReg() {
		SkeetoSettingsRegister({ "hud_gate", &HudGateSettingsSave, &HudGateSettingsLoad, &HudGateSettingsResetDefaults });
	}
};
static HudGateSettingsReg g_hudGateSettingsReg;
