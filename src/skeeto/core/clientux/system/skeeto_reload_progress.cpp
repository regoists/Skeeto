#include "clientux/system/skeeto_reload_progress.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/engine/skeeto_netvars.h"
#include <algorithm>
#include <cstdint>

namespace {
struct ReloadInterval {
	int weapon = 0;
	float peak = 0.f;
	bool observed = false;
};

ReloadInterval interval;

ReloadProgress ReadProgress() {
	if (g_offNextPrimaryAttack < 0 || g_offNextPrimaryAttack > skmem::kEntFieldMaxOff) return {};
	if (g_offActiveWeapon < 0 || g_offActiveWeapon > skmem::kEntFieldMaxOff) return {};
	const int local = EngLocal();
	if (local <= 0) return {};
	// The base and field can occupy different pages. Guard the object and
	// copy each complete field before using its value.
	void* me = EntGet(local);
	int handle = 0;
	if (!EntReadable(me) || !EntRead(me, g_offActiveWeapon, &handle) || handle == -1 || handle == 0) return {};
	const int idx = EntIndexFromHandle(handle);
	if (idx <= 0) return {};
	void* weapon = EntGet(idx);
	float next = 0.f;
	if (!EntReadable(weapon) || !EntRead(weapon, g_offNextPrimaryAttack, &next)) return {};

	ReloadProgress sample;
	sample.fireRemaining = std::clamp(next - EngClientCurTime(), 0.f, 5.f);
	uint8_t reloading = 0;
	if (EntRead(weapon, g_offInReload, &reloading)) {
		sample.weaponHandle = handle;
		sample.reloading = reloading != 0;
	}
	return sample;
}
} // namespace

void ReloadProgressReset() {
	interval = {};
}

void ReloadProgressEndPaint() {
	if (!interval.weapon) return;
	if (!interval.observed) ReloadProgressReset();
	else interval.observed = false;
}

ReloadProgress ReloadProgressSample() {
	auto sample = ReadProgress();
	if (!sample.reloading) {
		if (interval.weapon) ReloadProgressReset();
		return sample;
	}

	// A new handle can reuse the previous weapon's entity index.
	if (interval.weapon != sample.weaponHandle || sample.fireRemaining > interval.peak) {
		interval.weapon = sample.weaponHandle;
		interval.peak = sample.fireRemaining > .05f ? sample.fireRemaining : .05f;
	}
	interval.observed = true;
	sample.fraction = std::clamp(1.f - sample.fireRemaining / interval.peak, 0.f, 1.f);
	return sample;
}
