#pragma once
extern int g_teamWorldNamesColor, g_teamWorldNamesSize;
extern unsigned long g_teamWorldFont;
extern bool g_optNativeWorldNames;
extern bool g_optTeamWorldNames; // independent survivor nameplates, disabled in realism

bool NativeWorldNamesWanted();
bool TeamWorldNamesWanted();

// Replacement names are drawable now, so the stock target ID may be parked.
bool TeamWorldNamesReady();
void TeamWorldHudPaint();
// Game/Paint thread: installs, removes and gates the stock player-label hook.
void WorldNamesStockPaintTick();
void TeamWorldHudInvalidateFonts();
