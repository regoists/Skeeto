#pragma once

struct ChapStatsRec;

inline constexpr int kCkptZkN = 9;

bool CkptZombieKillsReady();
// An invalid count or failed field read leaves the caller's sample unchanged.
bool CkptReadZombieKills(void* entity, int out[kCkptZkN]);

void ChapStatsApplyCheckpointFields(ChapStatsRec& record, void* entity);
