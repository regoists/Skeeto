#pragma once
// Modules register during process startup. Callback order across modules is unspecified.
#include "settings/skeeto_settings_fields.h"

#include <cstddef>
#include <cstdio>

using SkeetoSettingsResetFn = void (*)();
using SkeetoSettingsSaveFn = void (*)(FILE* f);
using SkeetoSettingsLoadFn = void (*)(const char* key, const char* value);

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
bool SkeetoSettingsSaveAll(FILE* f);
void SkeetoSettingsLoadDispatch(const char* key, const char* value);
void SkeetoSettingsLoadLine(const char* line); // Preserve the original value, including its line ending.
int SkeetoSettingsModuleCount();
const SkeetoSettingsModule* SkeetoSettingsModuleAt(int index);

template <std::size_t N>
bool SkeetoSettingsRegisterFields(const char* name, const SkeetoSettingsField (&fields)[N],
	SkeetoSettingsLoadFn load = nullptr, SkeetoSettingsResetFn reset = nullptr, bool exactKeys = false) {
	return SkeetoSettingsRegister({ name, nullptr, load, reset, fields, static_cast<int>(N), exactKeys });
}
