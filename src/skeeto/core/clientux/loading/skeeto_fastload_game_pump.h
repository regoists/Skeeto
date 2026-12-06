#pragma once

namespace skload {
enum class Status { Off, Ready, Unsupported, Conflict, PatchFailed };
}

// Read-only status for the menu; called on the game/Paint thread.
skload::Status FastLoadAttachStatus();
skload::Status FastLoadDisplayStatus();
bool FastLoadLocalTransitionActive();

void FastLoadGamePump();
void FastLoadBeginLocalReady(bool background);
