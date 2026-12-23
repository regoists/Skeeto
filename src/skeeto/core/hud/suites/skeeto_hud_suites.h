#pragma once
#include "hud/suites/skeeto_hud_suite_ids.h"

// Main-thread HUD suites. Only take over native panels after a successful game paint.
bool HudSuitesWanted();
bool HudSuitesReplacingStock();
bool HudSuitesReplacingWeapon();
bool HudSuitesNeedKillFeed();
bool HudSuitesBegin();
void HudSuitesPaint();
void HudSuitesReset();
