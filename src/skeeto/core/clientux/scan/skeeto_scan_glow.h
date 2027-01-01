#pragma once
#include <cstdint>

struct CampaignOutlineSlot;

namespace scan_glow {
// Both pulses share one registration per network entity. Paint owns the slots.
bool Prepare(uintptr_t setGlowType);
bool Acquire(CampaignOutlineSlot& slot, void* entity, int handle, int kind, int color, int range);
bool Refresh(CampaignOutlineSlot& slot, void* entity, int color, int range);
void Release(CampaignOutlineSlot& slot, bool restore);
}
