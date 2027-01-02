#pragma once

struct ChapStatsRec;

// The runtime owns the resolved checkpoint offsets.
bool ChapStatsCheckpointHasStat(int stat);

bool ChapStatsScoreHudCaptureWanted(int uid);
int ChapStatsScoreTotal(const ChapStatsRec& record);
