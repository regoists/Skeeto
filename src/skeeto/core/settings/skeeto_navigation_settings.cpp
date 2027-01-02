#include "navigation/skeeto_navigation.h"
#include "settings/skeeto_settings_registry.h"

#include <cstdio>
#include <cstring>

static void NavigationSettingsSave(SkeetoSettingsSnapshot& out) {
	for (int i = 0; i < skeeto_nav::kSettingCount; ++i)
		out.Print("%s=%d\n", skeeto_nav::Key(i), skeeto_nav::Get(i));
	for (int i = 0; i < skeeto_nav::kRadarSettingCount; ++i)
		out.Print("%s=%d\n", skeeto_nav::RadarKey(i), skeeto_nav::RadarGet(i));
}

static void NavigationSettingsLoad(const char* key, const char* value) {
	if (!key || !value) return;
	int v = 0;
	if (!_strnicmp(key, "supply_radar_", 13)) {
		for (int i = 0; i < skeeto_nav::kRadarSettingCount; ++i) {
			if (_stricmp(key, skeeto_nav::RadarKey(i))) continue;
			if (sscanf(value, "%d", &v) != 1) return;
			skeeto_nav::RadarSet(i, v);
			return;
		}
		return;
	}
	if (!_strnicmp(key, "skeeto_nav_", 11)) {
		for (int i = 0; i < skeeto_nav::kSettingCount; ++i) {
			if (_stricmp(key, skeeto_nav::Key(i))) continue;
			if (sscanf(value, "%d", &v) != 1) return;
			skeeto_nav::Set(i, v);
			return;
		}
	}
}

static void NavigationSettingsResetDefaults() {
	skeeto_nav::ResetDefaults();
	skeeto_nav::RadarResetDefaults();
}

static void NavigationClaims(void* ctx, SkeetoSettingsVisitFn visit) {
	for (int i = 0; i < skeeto_nav::kSettingCount; ++i)
		visit(ctx, skeeto_nav::Key(i));
	for (int i = 0; i < skeeto_nav::kRadarSettingCount; ++i)
		visit(ctx, skeeto_nav::RadarKey(i));
}

struct NavigationSettingsReg {
	NavigationSettingsReg() {
		SkeetoSettingsRegister({ "navigation", &NavigationSettingsSave, &NavigationSettingsLoad, &NavigationSettingsResetDefaults, nullptr, 0, false, &NavigationClaims });
	}
};
static NavigationSettingsReg g_navigationSettingsReg;