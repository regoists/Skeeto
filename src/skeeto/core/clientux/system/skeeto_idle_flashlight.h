#pragma once

struct IdleRecoverySettings {
	bool flashlight = false;
	bool view = false;
	bool person = false;
	bool weapon = false;
};
extern const IdleRecoverySettings& g_idleRecovery;

// Swap and round events mark transitions. Paint performs any deferred
// changes against the current local player.
void IdleFlashlightToggle();
void IdleFlashlightPump();
void IdleFlashlightRoundBoundary();
void IdleFlashlightOnSwap(const char* evName, int playerUid, int botUid);
bool IdleFlashlightDeferredBrightness(float& value);
void IdleFlashlightBrightWrite(float v);
bool IdleFlashMuteActive();

void IdleViewRestoreToggle();
void IdleViewRestorePump();
void IdleViewRestoreReset();
void IdleViewRestoreOnSwap(const char* evName, int playerUid, int botUid);
bool IdleViewRestoreBusy();

void IdlePersonRestoreToggle();
void IdlePersonRestorePump();
void IdlePersonRestoreReset();
void IdlePersonRestoreOnSwap(const char* name, int player, int bot);

void IdleWepRestoreToggle();
void IdleWepRestorePump();
void IdleWepRestoreReset();
void IdleWepRestoreOnSwap(const char* evName, int playerUid, int botUid);
