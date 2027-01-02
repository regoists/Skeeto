#pragma once

enum class ChapStatsPhase;

// A round_start can settle old rows before restarting the clock.
// game_newmap starts a fresh archive identity without triggering a freeze.
void MainUiBattleOnEventBeforeChapterStats(const char* eventName);
void MainUiBattleOnStatsPhase(ChapStatsPhase phase);
void MainUiBattleOnChapterStart();
void MainUiBattleOnDisconnect();
// Runs even with the homepage hidden. Reuse the hub's tick sample.
void MainUiBattleTick(unsigned long now);
