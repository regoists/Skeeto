#include "hud/world/skeeto_si_head_mark.h"
#include "settings/skeeto_settings_registry.h"
#include <atomic>
#include <cstdio>
#include <cstring>

namespace {
std::atomic_bool enabled{false};
std::atomic_bool kinds[kSiHeadMarkKindCount] = {
	true, true, true, true, true, true, true, false
};
const char* const kKindKeys[kSiHeadMarkKindCount] = {
	"world_si_head_mark_smoker",
	"world_si_head_mark_boomer",
	"world_si_head_mark_hunter",
	"world_si_head_mark_spitter",
	"world_si_head_mark_jockey",
	"world_si_head_mark_charger",
	"world_si_head_mark_witch",
	"world_si_head_mark_tank",
};

void Save(FILE* f) {
	std::fprintf(f, "world_si_head_mark=%d\n", SiHeadMarkEnabled() ? 1 : 0);
	for (int i = 0; i < kSiHeadMarkKindCount; ++i)
		std::fprintf(f, "%s=%d\n", kKindKeys[i], SiHeadMarkKindEnabled(i) ? 1 : 0);
}
void Read(const char* key, const char* value) {
	int v = 0;
	if (std::strcmp(key, "world_si_head_mark") == 0 && std::sscanf(value, "%d", &v) == 1) {
		SiHeadMarkSetEnabled(v != 0);
		return;
	}
	for (int i = 0; i < kSiHeadMarkKindCount; ++i) {
		if (std::strcmp(key, kKindKeys[i]) == 0 && std::sscanf(value, "%d", &v) == 1) {
			SiHeadMarkSetKindEnabled(i, v != 0);
			return;
		}
	}
}
void Reset() {
	SiHeadMarkSetEnabled(false);
	for (int i = 0; i < kSiHeadMarkKindCount; ++i)
		SiHeadMarkSetKindEnabled(i, i != kSiHeadMarkTank);
}
struct Register {
	Register() { SkeetoSettingsRegister({"si_head_mark", Save, Read, Reset}); }
} registration;
}

bool SiHeadMarkEnabled() { return enabled.load(std::memory_order_relaxed); }
void SiHeadMarkSetEnabled(bool value) { enabled.store(value, std::memory_order_relaxed); }
bool SiHeadMarkKindEnabled(int kind) {
	if (kind < 0 || kind >= kSiHeadMarkKindCount) return false;
	return kinds[kind].load(std::memory_order_relaxed);
}
void SiHeadMarkSetKindEnabled(int kind, bool value) {
	if (kind < 0 || kind >= kSiHeadMarkKindCount) return;
	kinds[kind].store(value, std::memory_order_relaxed);
}
bool SiHeadMarkWanted() {
	if (!SiHeadMarkEnabled()) return false;
	for (int i = 0; i < kSiHeadMarkKindCount; ++i)
		if (SiHeadMarkKindEnabled(i)) return true;
	return false;
}
