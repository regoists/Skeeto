#include "settings/skeeto_settings_registry.h"

#include <cstring>

static SkeetoSettingsModule g_mods[kSkeetoSettingsMaxModules]{};
static int g_modN = 0;

static SkeetoSettingsRegistrationFailure g_firstFailure{};

static bool RejectRegistration(const char* module, const char* reason,
	const char* key = nullptr, const char* owner = nullptr) {
	if (!g_firstFailure.reason) g_firstFailure = {module, reason, key, owner};
	return false;
}

// Runs once per table row during static init; a linear scan stays negligible.
static const char* DeclaredOwner(const char* key) {
	for (int i = 0; i < g_modN; ++i)
		for (int j = 0; j < g_mods[i].fieldCount; ++j)
			if (g_mods[i].fields[j].key && !_stricmp(g_mods[i].fields[j].key, key))
				return g_mods[i].name;
	return nullptr;
}

bool SkeetoSettingsRegister(const SkeetoSettingsModule& mod) {
	if (!mod.name || !mod.name[0]) return RejectRegistration("(unnamed)", "missing name");
	if (!mod.save && !mod.load && !mod.fields) return RejectRegistration(mod.name, "missing persistence callbacks");
	for (int i = 0; i < g_modN; ++i) {
		if (!_stricmp(g_mods[i].name, mod.name))
			return RejectRegistration(mod.name, "duplicate name");
	}
	if (g_modN >= kSkeetoSettingsMaxModules) return RejectRegistration(mod.name, "registry full");
	if (mod.fields && mod.save) return RejectRegistration(mod.name, "both table and save callback");
	for (int i = 0; i < mod.fieldCount; ++i) {
		const char* key = mod.fields[i].key;
		if (!key) continue;
		const char* owner = DeclaredOwner(key);
		for (int j = 0; j < i && !owner; ++j)
			if (mod.fields[j].key && !_stricmp(mod.fields[j].key, key)) owner = mod.name;
		if (owner) return RejectRegistration(mod.name, "duplicate key", key, owner);
	}
	g_mods[g_modN++] = mod;
	return true;
}

SkeetoSettingsRegistrationFailure SkeetoSettingsFirstRegistrationFailure() {
	return g_firstFailure;
}

void SkeetoSettingsResetAll() {
	for (int i = 0; i < g_modN; ++i) {
		SkeetoSettingsFieldsReset(g_mods[i].fields, g_mods[i].fieldCount);
		if (g_mods[i].reset)
			g_mods[i].reset();
	}
}

bool SkeetoSettingsSaveAll(FILE* f) {
	if (!f || g_firstFailure.reason) return false;
	for (int i = 0; i < g_modN; ++i) {
		if (g_mods[i].fields)
			SkeetoSettingsFieldsSave(f, g_mods[i].fields, g_mods[i].fieldCount);
		else if (g_mods[i].save)
			g_mods[i].save(f);
	}
	return true;
}

void SkeetoSettingsLoadDispatch(const char* key, const char* value) {
	if (!key || !key[0]) return;
	for (int i = 0; i < g_modN; ++i) {
		SkeetoSettingsFieldsLoad(g_mods[i].fields, g_mods[i].fieldCount, key, value, g_mods[i].exactKeys);
		if (g_mods[i].load)
			g_mods[i].load(key, value);
	}
}

int SkeetoSettingsModuleCount() {
	return g_modN;
}

const SkeetoSettingsModule* SkeetoSettingsModuleAt(int index) {
	return index >= 0 && index < g_modN ? &g_mods[index] : nullptr;
}

void SkeetoSettingsLoadLine(const char* line) {
	const char* equal = strchr(line, '=');
	if (!equal || equal == line) return;
	char key[128];
	const auto length = static_cast<std::size_t>(equal - line);
	if (length >= sizeof(key)) return; // a truncated prefix could match another key
	memcpy(key, line, length);
	key[length] = 0;
	SkeetoSettingsLoadDispatch(key, equal + 1);
}
