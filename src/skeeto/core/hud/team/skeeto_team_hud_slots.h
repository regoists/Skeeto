#pragma once
// Read-only view of the teammate samples owned by skeeto_team_hud.cpp.
#include "hud/satellite/skeeto_hud.h"

// Remote survivors from the last TeamHudGather; check `present` per slot.
const TeamHudSlot (&TeamHudRemoteSlots())[kTeamHudMax];
COLORREF TeamHudHpCol(const TeamHudSlot& s);
