#pragma once

// The archive reads the old live roster before chapter display rows merge
// takeovers. A reset discards only pending submissions.
enum class ChapStatsPhase { Reset, Live, BeforeFreeze };

// Only the Paint dispatcher owns this sequence. Keep the phase local to the
// current callback so display work cannot outlive its sampled engine state.
[[nodiscard]] ChapStatsPhase ChapStatsPreparePaint();
void ChapStatsFinishPaint(ChapStatsPhase phase);

// Both Paint and the round_start fallback can freeze already prepared rows.
// No entity refresh, font binding or avatar work belongs to this operation.
void ChapStatsFreezeChapter();
void ChapStatsTransitionPaint(bool uiPanels, bool inGamePanels);
void ChapStatsOnToggle();
