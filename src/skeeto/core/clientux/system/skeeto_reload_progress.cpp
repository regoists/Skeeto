#include "clientux/system/skeeto_reload_progress.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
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
	if (g_offNextPrimaryAttack < 0 || g_offNextPrimaryAttack > 0x4000) return {};
	if (g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000) return {};
	const int local = EngLocal();
	if (local <= 0) return {};
	void* me = EntGet(local);
	if (!EntReadable(me)) return {};
	const int handle = *reinterpret_cast<int*>(static_cast<uint8_t*>(me) + g_offActiveWeapon);
	if (handle == -1 || handle == 0) return {};
	const int idx = EntIndexFromHandle(handle);
	if (idx <= 0) return {};
	auto* weapon = static_cast<uint8_t*>(EntGet(idx));
	if (!EntReadable(weapon) || !PtrCommitted(weapon + g_offNextPrimaryAttack)) return {};

	ReloadProgress sample;
	const float next = *reinterpret_cast<float*>(weapon + g_offNextPrimaryAttack);
	sample.fireRemaining = std::clamp(next - EngClientCurTime(), 0.f, 5.f);
	if (g_offInReload >= 0 && g_offInReload <= 0x4000 && PtrCommitted(weapon + g_offInReload)) {
		sample.weaponHandle = handle;
		sample.reloading = weapon[g_offInReload] != 0;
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
