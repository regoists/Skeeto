#include "settings/skeeto_settings_registry.h"

#include <cstring>

static SkeetoSettingsModule g_mods[kSkeetoSettingsMaxModules]{};
static int g_modN = 0;

static SkeetoSettingsRegistrationFailure g_firstFailure{};

static bool RejectRegistration(const char* module, const char* reason,
	const char* key = nullptr, const char* owner = nullptr) {
	// Generated claims may reuse a stack buffer on the next visit.
	static char failedKey[128];
	if (!g_firstFailure.reason) {
		if (key) strncpy_s(failedKey, key, _TRUNCATE);
		g_firstFailure = {module, reason, key ? failedKey : nullptr, owner};
	}
	return false;
}

struct ClaimLookup {
	const char* key;
	bool found;
};

static const char* DeclaredOwner(const char* key) {
	for (int i = 0; i < g_modN; ++i) {
		const auto& mod = g_mods[i];
		for (int j = 0; j < mod.fieldCount; ++j)
			if (mod.fields[j].key && !_stricmp(mod.fields[j].key, key)) return mod.name;
		if (!mod.claims) continue;
		ClaimLookup lookup{key, false};
		mod.claims(&lookup, [](void* ctx, const char* candidate) {
			auto& match = *static_cast<ClaimLookup*>(ctx);
			if (candidate && !_stricmp(candidate, match.key)) match.found = true;
		});
		if (lookup.found) return mod.name;
	}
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
	bool custom = mod.save || mod.load;
	for (int i = 0; i < mod.fieldCount; ++i)
		if (mod.fields[i].write) custom = true;
	if (custom && !mod.claims)
		return RejectRegistration(mod.name, "missing key claims");
	for (int i = 0; i < mod.fieldCount; ++i) {
		const char* key = mod.fields[i].key;
		if (!key) continue;
		const char* owner = DeclaredOwner(key);
		for (int j = 0; j < i && !owner; ++j)
			if (mod.fields[j].key && !_stricmp(mod.fields[j].key, key)) owner = mod.name;
		if (owner) return RejectRegistration(mod.name, "duplicate key", key, owner);
	}
	// Check each new declaration against all earlier owners, in either order.
	if (mod.claims) {
		struct Incoming { const char* name; bool rejected; } incoming{mod.name, false};
		mod.claims(&incoming, [](void* ctx, const char* key) {
			auto& row = *static_cast<Incoming*>(ctx);
			if (!key || row.rejected) return;
			if (const char* owner = DeclaredOwner(key)) {
				RejectRegistration(row.name, "duplicate key", key, owner);
				row.rejected = true;
			}
		});
		if (incoming.rejected) return false;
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

bool SkeetoSettingsSaveAll(SkeetoSettingsSnapshot& out) {
	if (g_firstFailure.reason) return false;
	out.Reset();
	for (int i = 0; i < g_modN; ++i) {
		if (g_mods[i].fields)
			SkeetoSettingsFieldsSave(out, g_mods[i].fields, g_mods[i].fieldCount);
		else if (g_mods[i].save)
			g_mods[i].save(out);
	}
	return out.Valid();
}

void SkeetoSettingsLoadDispatch(const char* key, const char* value) {
	if (!key || !key[0] || g_firstFailure.reason) return;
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
