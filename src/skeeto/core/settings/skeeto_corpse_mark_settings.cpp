#include "hud/world/skeeto_corpse_mark.h"
#include "settings/skeeto_settings_registry.h"
#include <atomic>
#include <cstring>

namespace {
std::atomic_bool enabled{false};
void Save(FILE* f) { std::fprintf(f, "world_corpse_mark=%d\n", CorpseMarkEnabled() ? 1 : 0); }
void Read(const char* key, const char* value) {
	int v = 0;
	if (std::strcmp(key, "world_corpse_mark") == 0 && std::sscanf(value, "%d", &v) == 1)
		CorpseMarkSetEnabled(v != 0);
}
void Reset() { CorpseMarkSetEnabled(false); }
struct Register {
	Register() { SkeetoSettingsRegister({"corpse_mark", Save, Read, Reset}); }
} registration;
}

bool CorpseMarkEnabled() { return enabled.load(std::memory_order_relaxed); }
void CorpseMarkSetEnabled(bool value) { enabled.store(value, std::memory_order_relaxed); }
