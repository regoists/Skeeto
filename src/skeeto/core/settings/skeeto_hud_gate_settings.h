#pragma once

#include "bus/skeeto_host.h"
#include "hud/satellite/skeeto_hud.h"

extern bool g_optHudResolutionScale;
extern int g_hudResolutionScaleRawPct;

bool HudCustomHidden();
void HudGateSettingsResetDefaults();
void HudGateSettingsLoadBegin();