#pragma once

namespace skload {
enum class Status { Off, Ready, Unsupported, Conflict, PatchFailed };
}

// Read-only status for the menu; called on the game/Paint thread.
skload::Status FastLoadAttachStatus();
skload::Status FastLoadDisplayStatus();
bool FastLoadLocalTransitionActive();

void FastLoadGamePump();
// Keep phase calls at the original positions around the native callbacks.
void FastLoadBeforeServerLevelInit(bool background);
void FastLoadAfterServerLevelInit(bool loaded, bool background);
void FastLoadBeforeServerLevelShutdown();
void FastLoadAfterServerLevelShutdown();
void FastLoadOnClientLevelInit(const char* mapName);
void FastLoadOnMapTransition();
bool FastLoadHoldsFrozenPreview();

enum class FastLoadProbeRequest { None, Disable, Enable, Reset, Report };
void FastLoadSetCommand(int mask);
void FastLoadRequestProbe(FastLoadProbeRequest request, bool pumpIfOwner);
