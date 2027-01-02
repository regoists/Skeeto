#pragma once
// Registration order is file order. Bind constant-initialized defaults only.
// Never use another module's registration callback to initialize a field.
#include "settings/skeeto_settings_fields.h"

#include <cstddef>
#include <cstdio>

using SkeetoSettingsResetFn = void (*)();
using SkeetoSettingsSaveFn = void (*)(SkeetoSettingsSnapshot& out);
using SkeetoSettingsLoadFn = void (*)(const char* key, const char* value);
using SkeetoSettingsVisitFn = void (*)(void* ctx, const char* key);
using SkeetoSettingsClaimsFn = void (*)(void* ctx, SkeetoSettingsVisitFn visit);

struct SkeetoSettingsModule {
	const char* name;
	SkeetoSettingsSaveFn save; // may be null
	SkeetoSettingsLoadFn load; // may be null; called for every key=value line
	SkeetoSettingsResetFn reset = nullptr; // independent defaults before the first key is read
	// Declarative settings. A module with a table has no save callback: the table
	// is the output order. load/reset then only cover what the table cannot.
	const SkeetoSettingsField* fields = nullptr;
	int fieldCount = 0;
	bool exactKeys = false; // table keys match case-sensitively
	// Custom writers and load-only keys. Field keys are claimed from the table.
	SkeetoSettingsClaimsFn claims = nullptr;
};

// Bounded table; modules register at process init (before first LoadSettings).
constexpr int kSkeetoSettingsMaxModules = 128;

struct SkeetoSettingsRegistrationFailure {
	const char* module;
	const char* reason;
	const char* key;   // the doubly declared key, if that is the reason
	const char* owner; // module that declared it first
};

bool SkeetoSettingsRegister(const SkeetoSettingsModule& mod);
SkeetoSettingsRegistrationFailure SkeetoSettingsFirstRegistrationFailure();
void SkeetoSettingsResetAll();
bool SkeetoSettingsSaveAll(SkeetoSettingsSnapshot& out);
void SkeetoSettingsLoadDispatch(const char* key, const char* value);
void SkeetoSettingsLoadLine(const char* line); // Preserve the original value, including its line ending.
int SkeetoSettingsModuleCount();
const SkeetoSettingsModule* SkeetoSettingsModuleAt(int index);

template <std::size_t N>
bool SkeetoSettingsRegisterFields(const char* name, const SkeetoSettingsField (&fields)[N],
	SkeetoSettingsLoadFn load = nullptr, SkeetoSettingsResetFn reset = nullptr, bool exactKeys = false,
	SkeetoSettingsClaimsFn claims = nullptr) {
	return SkeetoSettingsRegister({ name, nullptr, load, reset, fields, static_cast<int>(N), exactKeys, claims });
}

inline void SkeetoSettingsVisitLiteral(void* ctx, SkeetoSettingsVisitFn visit, const char* const* keys, int count) {
	for (int i = 0; i < count; ++i)
		if (keys[i]) visit(ctx, keys[i]);
}
