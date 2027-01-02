#pragma once

void IdleSwapHudOnSwapEvent(const char* evName, int playerUid, int botUid);
void IdleSwapHudClearQuiet();
bool IdleSwapHudQuietActive();
bool IdleSwapDeferEntityHud(bool menuPreview);
