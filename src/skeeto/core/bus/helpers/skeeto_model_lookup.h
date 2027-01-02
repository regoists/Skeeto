#pragma once

// Engine-thread lookup. Consume the returned name immediately, before any map reset.
// Spectator inventory and confirmed portraits may opt in while ordinary effects stay quiet.
bool LocalIsSpectating();
const char* ClientModelName(int modelIndex, bool allowWhileSpectating = false);
void ResetClientModelNames();
