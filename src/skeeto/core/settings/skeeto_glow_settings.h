#pragma once

#include "shared/skeeto_client_perf_types.h"
#include "hud/satellite/skeeto_hud.h"

extern int g_survivorGlowColor[kTeamHudCharMax];
extern bool g_optSurvivorGlowAlways;
extern int g_survivorGlowBrightnessPct;
extern int g_survivorGlowBlurPct;

void GlowSettingsLoadBegin();