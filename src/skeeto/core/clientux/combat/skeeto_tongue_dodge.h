#pragma once

bool TongueDodgeEnabled();
void TongueDodgeToggle();
void TongueDodgeResolve(int currentTipTarget);
void TongueDodgeReset();
// The macro timeline yields idle and takeover to a dodge in progress.
bool TongueDodgeAllowsMacroIdle(bool starting);
void TongueDodgeOnSwap(int playerUid, int botUid, bool takeover);
void TongueDodgePump(bool inPlay, bool allowStart);
