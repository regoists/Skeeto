#include "hud/world/skeeto_si_head_mark.h"
#include "settings/skeeto_settings_registry.h"
#include "clientux/scan/skeeto_acid_outline.h"
#include <atomic>
#include <cstdio>
#include <cstring>

namespace {
constexpr int kRed = 5;
int markColor = kRed;
std::atomic_bool enabled{false};
std::atomic_bool kinds[kSiHeadMarkKindCount] = {
	true, true, true, true, true, true, true, false
};
const SkeetoSettingsField kFields[] = {
	SkeetoField("world_si_head_mark", enabled),
	SkeetoField("world_si_head_mark_color", markColor).Reject(0, kAcidOutlineColorCount - 1),
	SkeetoField("world_si_head_mark_smoker", kinds[0]),
	SkeetoField("world_si_head_mark_boomer", kinds[1]),
	SkeetoField("world_si_head_mark_hunter", kinds[2]),
	SkeetoField("world_si_head_mark_spitter", kinds[3]),
	SkeetoField("world_si_head_mark_jockey", kinds[4]),
	SkeetoField("world_si_head_mark_charger", kinds[5]),
	SkeetoField("world_si_head_mark_witch", kinds[6]),
	SkeetoField("world_si_head_mark_tank", kinds[7]),
};
static_assert(sizeof(kFields) / sizeof(kFields[0]) == kSiHeadMarkKindCount + 2, "one row per marked kind");
struct Register {
	Register() { SkeetoSettingsRegisterFields("si_head_mark", kFields, nullptr, nullptr, true); }
} registration;
}

COLORREF SiHeadMarkColorRgb() {
	return markColor == kRed ? RGB(255, 36, 36) : AcidOutlineColorRgb(markColor);
}
const wchar_t* SiHeadMarkColorName() { return AcidOutlineColorName(markColor); }
void SiHeadMarkAdjustColor(int direction) {
	markColor = (markColor + (direction < 0 ? -1 : 1) + kAcidOutlineColorCount) % kAcidOutlineColorCount;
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
