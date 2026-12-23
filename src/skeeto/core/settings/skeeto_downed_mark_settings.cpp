#include "hud/world/skeeto_downed_mark.h"
#include "settings/skeeto_settings_registry.h"
#include <atomic>
#include <cstring>

namespace {
std::atomic_bool enabled{false};
const SkeetoSettingsField kFields[] = {
	SkeetoField("world_downed_mark", enabled),
};
struct Register {
	Register() { SkeetoSettingsRegisterFields("downed_mark", kFields, nullptr, nullptr, true); }
} registration;
}

bool DownedMarkEnabled() { return enabled.load(std::memory_order_relaxed); }
void DownedMarkSetEnabled(bool value) { enabled.store(value, std::memory_order_relaxed); }
