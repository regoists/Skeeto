#pragma once

#include "hud/world/skeeto_world_notice_state.h"

// The marker and the mate alert share the same pin and release observations.
extern bool g_optWorldRescue;
void WorldRescueToggle();
void WorldRescueOptionsChanged();
void WorldRescueReset();
void WorldRescueForgetPlayer(int slot);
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
