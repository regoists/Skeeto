#pragma once

bool ChapStatsQuietWanted();
bool ChapStatsLiveWanted();
bool ChapStatsPaint(bool quiet);

// Performs the existing game-thread roster reads in the runtime.
void ChapStatsRefreshPlayers();
