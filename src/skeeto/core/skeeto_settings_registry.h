#pragma once
// Settings key registry: modules register key↔save/load callbacks.
// SaveSettings/LoadSettings gradually iterate this table instead of owning every fprintf.
// MenuPaint stays in the bus until page descriptors fully replace it.
#include <cstdio>

using SkeetoSettingsSaveFn = void (*)(FILE* f);
using SkeetoSettingsLoadFn = void (*)(const char* key, const char* value);

struct SkeetoSettingsModule {
	const char* name;
	SkeetoSettingsSaveFn save; // may be null
	SkeetoSettingsLoadFn load; // may be null; called for every key=value line
};

// Bounded table; modules register at process init (before first LoadSettings).
constexpr int kSkeetoSettingsMaxModules = 64;

bool SkeetoSettingsRegister(const SkeetoSettingsModule& mod);
void SkeetoSettingsSaveAll(FILE* f);
void SkeetoSettingsLoadDispatch(const char* key, const char* value);
int SkeetoSettingsModuleCount();
