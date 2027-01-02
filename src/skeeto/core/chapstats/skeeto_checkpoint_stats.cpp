#include "chapstats/skeeto_checkpoint_stats.h"
#include "chapstats/skeeto_chapstats_model.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_memread.h"

#include <cstring>

static bool ValidCount(int value) {
	return value >= 0 && value <= 1000000;
}

bool CkptZombieKillsReady() {
	return g_offCkptZombieKills >= 0 && g_offCkptZombieKills <= skmem::kEntFieldMaxOff;
}

bool CkptReadZombieKills(void* entity, int out[kCkptZkN]) {
	int counts[kCkptZkN];
	if (!out || !EntReadBlock(entity, g_offCkptZombieKills, counts, sizeof(counts))) return false;
	for (int value : counts)
		if (!ValidCount(value)) return false;
	std::memcpy(out, counts, sizeof(counts));
	return true;
}

static bool CkptReadIntField(void* entity, int offset, int* out) {
	return EntRead(entity, offset, out) && ValidCount(*out);
}

void ChapStatsApplyCheckpointFields(ChapStatsRec& record, void* e) {
	int v = 0;
	if (CkptReadIntField(e, g_offCkptHeadshots, &v) && v > record.st[kCsHs])
		record.st[kCsHs] = v;
	if (CkptReadIntField(e, g_offCkptIncaps, &v)) record.st[kCsIncap] = v;
	if (CkptReadIntField(e, g_offCkptDeaths, &v)) record.st[kCsDeath] = v;
	if (CkptReadIntField(e, g_offCkptReviveOther, &v)) record.st[kCsRevive] = v;
	if (CkptReadIntField(e, g_offCheckpointDamageToTank, &v)) record.st[kCsTankDmg] = v;
	if (CkptReadIntField(e, g_offCheckpointDamageToWitch, &v)) record.st[kCsWitchDmg] = v;
}
