#pragma once

#include "bus/skeeto_host.h"
#include "hud/satellite/skeeto_hud.h"

constexpr int kHudNudgeMax = 8;
extern bool g_optSignalHud;
extern int g_hudNudgeStep;
inline int HudPositionStep(bool fast, int largeStep = 32) {
	return fast ? largeStep : g_hudNudgeStep;
}

extern bool g_optHudResolutionScale;
extern bool g_optHudSteamAvatars;
extern bool g_optStockHudSteamAvatars;
extern int g_hudResolutionScaleRawPct;

bool HudCustomHidden();
void HudGateSettingsResetDefaults();
void HudGateSettingsLoadBegin();
