#pragma once
// Survivor name tags and overhead health; also owns the stock CPlayerLabel
// Paint slot.

extern bool g_optTeamWorldNames; // independent survivor nameplates, disabled in realism

// Replacement names are drawable now, so the stock target ID may be parked.
bool TeamWorldNamesReady();
void TeamWorldHudPaint();
// Game/Paint thread: installs, removes and gates the stock player-label hook.
void WorldNamesStockPaintTick();
void TeamWorldNamesInvalidateFont();
