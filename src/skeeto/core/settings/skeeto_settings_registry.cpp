#include "settings/skeeto_settings_registry.h"

#include <cstring>

static SkeetoSettingsModule g_mods[kSkeetoSettingsMaxModules]{};
static int g_modN = 0;

bool SkeetoSettingsRegister(const SkeetoSettingsModule& mod) {
	if (!mod.name || !mod.name[0]) return false;
	if (!mod.save && !mod.load) return false;
	if (g_modN >= kSkeetoSettingsMaxModules) return false;
	for (int i = 0; i < g_modN; ++i) {
		if (!_stricmp(g_mods[i].name, mod.name)) {
			g_mods[i] = mod;
			return true;
		}
	}
	g_mods[g_modN++] = mod;
	return true;
}

void SkeetoSettingsSaveAll(FILE* f) {
	if (!f) return;
	for (int i = 0; i < g_modN; ++i) {
		if (g_mods[i].save)
			g_mods[i].save(f);
	}
}

void SkeetoSettingsLoadDispatch(const char* key, const char* value) {
	if (!key || !key[0]) return;
	for (int i = 0; i < g_modN; ++i) {
		if (g_mods[i].load)
			g_mods[i].load(key, value);
	}
}

int SkeetoSettingsModuleCount() {
	return g_modN;
}
