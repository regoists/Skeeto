#include "hud/world/skeeto_corpse_mark.h"
#include "settings/skeeto_settings_registry.h"
#include <atomic>
#include <cstring>

namespace {
std::atomic_bool enabled{false};
const SkeetoSettingsField kFields[] = {
	SkeetoField("world_corpse_mark", enabled),
};
struct Register {
	Register() { SkeetoSettingsRegisterFields("corpse_mark", kFields, nullptr, nullptr, true); }
} registration;
}

bool CorpseMarkEnabled() { return enabled.load(std::memory_order_relaxed); }
void CorpseMarkSetEnabled(bool value) { enabled.store(value, std::memory_order_relaxed); }
