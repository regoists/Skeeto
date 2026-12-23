#include "hud/world/skeeto_tank_rock_path.h"
#include "settings/skeeto_settings_registry.h"
#include <atomic>
#include <cstring>

namespace {
std::atomic_bool enabled{false};
const SkeetoSettingsField kFields[] = {
	SkeetoField("world_tank_rock_path", enabled),
};
struct Register {
	Register() { SkeetoSettingsRegisterFields("tank_rock_path", kFields, nullptr, nullptr, true); }
} registration;
}

bool TankRockPathEnabled() { return enabled.load(std::memory_order_relaxed); }
void TankRockPathSetEnabled(bool value) { enabled.store(value, std::memory_order_relaxed); }
