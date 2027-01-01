#pragma once
#include "hud/suites/skeeto_hud_suite_ids.h"

// Main-thread HUD suites. Only take over native panels after a successful game paint.
struct TeamHudSlot;
struct DirectorHudBounds;
bool HudSuitesWanted();
bool HudSuitesReplacingStock(const TeamHudSlot** survivor = nullptr);
bool HudSuitesReplacingWeapon();
bool HudSuitesNeedKillFeed();
bool HudSuitesBegin();
// Borrowed only within this Paint. Includes the survivor currently owned in idle mode.
const TeamHudSlot* HudSuitesPaint(DirectorHudBounds* bounds = nullptr);
void HudSuitesReset();
