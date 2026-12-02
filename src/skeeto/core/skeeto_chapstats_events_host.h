#pragma once

struct ChapStatsRec;

// The runtime supplies game-thread identity and checkpoint reads.
ChapStatsRec* ChapStatsRecFor(int uid);
bool ChapStatsUidIsSurvivor(int uid);
bool CkptZombieKillsReady();
bool ChapStatsCheckpointHasStat(int stat);
bool EventWeaponIsMelee(void* event);

// Freeze cached records without issuing Paint work on the event path.
void ChapStatsFreezeFromEvent();
bool ChapStatsScoreHudCaptureWanted(int uid);
int ChapStatsScoreTotal(const ChapStatsRec& record);
