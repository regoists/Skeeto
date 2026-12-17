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
enum SignalPart { SigKills, SigDirector, SigMemory, SigNetwork, SigTime, SigFeed, SigAmmo, SigAnnouncement, SigCount };
constexpr int kSignalAll = (1 << SigCount) - 1;
extern int g_signalMask;
extern bool g_optDeadPrint;
extern int g_deadPrintMask;
inline bool HudSuiteEnabled() { return g_optSignalHud || g_optDeadPrint; }
inline bool SignalEnabled(SignalPart part) {
	return HudSuiteEnabled() && ((g_optDeadPrint ? g_deadPrintMask : g_signalMask) & (1 << part)) && !HudCustomHidden();
}
void HudGateSettingsResetDefaults();
void HudGateSettingsLoadBegin();
