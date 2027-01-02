#pragma once

#include "hud/world/skeeto_world_notice_state.h"

// The marker and the mate alert share the same pin and release observations.
extern bool g_optWorldRescue;
void WorldRescueToggle();
void WorldRescueOptionsChanged();
void WorldRescueReset();
// Paint can discover a replacement after events for the new pawn have arrived.
// A spawn with no replacement token always starts a fresh life for the slot.
void WorldRescueForgetPlayer(int slot, const void* replacement = nullptr);
void WorldNoticeRescuePump();
WorldNoticeState WorldRescueSnapshot(DWORD now);

enum WorldPinKind : int {
	kWorldPinNone = 0,
	kWorldPinTongue = 1,
	kWorldPinPounce = 2,
	kWorldPinJockey = 3,
	kWorldPinCharger = 4,
};
void WorldNoticeOnControlStarted(void* ev, int kind);
void WorldNoticeOnPinShove(void* ev);
void WorldNoticeOnPinKill(void* ev);
// whoKey is userid or rescuer. Null only waits out the pin; it does not invent a rescuer.
void WorldNoticeOnPinEnd(void* ev, const char* whoKey);
void WorldNoticeOnReviveSuccess(void* ev);
void WorldNoticeOnDefibSuccess(void* ev);
