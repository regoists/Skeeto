#pragma once
// Client ConVar pins: force options, perf presets, vanilla director HUD and view roll.
void ClientUxApplyForceCvars(bool force);
void ClientUxApplyDirectorHud(bool force);
void ClientUxApplyViewRoll(bool force);
void ClientUxViewRollPump();
void ClientPerfPump();

// Set while sv_showhitboxes is pinned; the host clears it on map reset.
extern bool g_localDebugHitboxesApplied;
