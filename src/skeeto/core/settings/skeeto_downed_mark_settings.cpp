#include "hud/world/skeeto_downed_mark.h"
#include "settings/skeeto_settings_registry.h"
#include <atomic>
#include <cstring>

namespace {
std::atomic_bool enabled{false};
void Save(FILE* f) { std::fprintf(f, "world_downed_mark=%d\n", DownedMarkEnabled() ? 1 : 0); }
void Read(const char* key, const char* value) {
	int v = 0;
	if (std::strcmp(key, "world_downed_mark") == 0 && std::sscanf(value, "%d", &v) == 1)
		DownedMarkSetEnabled(v != 0);
}
void Reset() { DownedMarkSetEnabled(false); }
struct Register {
	Register() { SkeetoSettingsRegister({"downed_mark", Save, Read, Reset}); }
} registration;
}

bool DownedMarkEnabled() { return enabled.load(std::memory_order_relaxed); }
void DownedMarkSetEnabled(bool value) { enabled.store(value, std::memory_order_relaxed); }
