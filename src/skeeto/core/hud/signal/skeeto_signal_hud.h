#pragma once

// Main-thread HUD. Only take over native panels after a successful game paint.
bool SignalHudWanted();
bool SignalHudReplacingStock();
bool SignalHudBegin();
void SignalHudPaint();
void SignalHudReset();
