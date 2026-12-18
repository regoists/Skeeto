#pragma once
#include "hud/signal/skeeto_signal_hud.h"

#include "bus/skeeto_host.h"
#include "hud/satellite/skeeto_hud.h"

constexpr int kHudNudgeMax = 8;
extern HudSuite g_hudSuite;
extern int g_hudNudgeStep;
inline int HudPositionStep(bool fast, int largeStep = 32) {
	return fast ? largeStep : g_hudNudgeStep;
}

extern bool g_optHudResolutionScale;
extern bool g_optHudSteamAvatars;
extern bool g_optStockHudSteamAvatars;
extern int g_hudResolutionScaleRawPct;

bool HudCustomHidden();
enum SignalPart { SigKills, SigDirector, SigMemory, SigNetwork, SigTime, SigFeed, SigAmmo, SigAnnouncement, SigSelfOnly };
// Self only is a suite mode, outside the eight component bits saved in *_parts.
constexpr int kSignalAll = (1 << SigSelfOnly) - 1;
extern int g_signalMask;
extern int g_orbitMask;
extern int g_koiMask;
extern int g_deadPrintMask;
inline int& HudSuiteMask(HudSuite suite) {
	if (suite == HudSuite::Koi) return g_koiMask;
	return suite == HudSuite::Orbit ? g_orbitMask : suite == HudSuite::DeadPrint ? g_deadPrintMask : g_signalMask;
}
inline bool HudSuiteEnabled() { return g_hudSuite != HudSuite::Off; }
inline bool SignalEnabled(SignalPart part) {
	return HudSuiteEnabled() && (HudSuiteMask(g_hudSuite) & (1 << part)) && !HudCustomHidden();
}
void HudGateSettingsResetDefaults();
void HudGateSettingsLoadBegin();
