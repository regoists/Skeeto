#pragma once

// Startup shares the one-time setup with the Paint-thread override.
void XhairEngineUnlockCvars();
// The host checks readiness and Paint thread ownership before calling Sync.
void XhairEngineSync(void* engine, bool wantRing, bool wantCustom);
void XhairEngineSetCfOverride(void* engine, bool active);
bool XhairEngineHasOverride();
void XhairEngineInvalidate();
void XhairEngineNoteDisabled();
