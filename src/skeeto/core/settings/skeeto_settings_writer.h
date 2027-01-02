#pragma once

// The settings owner formats a complete replacement. A newer publication
// replaces the waiting one, never the snapshot being committed.
bool QueueSettingsSave();

// The existing worker calls this before exposing callbacks at startup, once
// per worker tick and for a final drain on orderly shutdown. No game reads.
void SettingsWriterPump(const char* path, bool closing = false);
