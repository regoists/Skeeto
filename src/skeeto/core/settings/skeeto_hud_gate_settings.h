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
enum SignalPart { SigKills, SigDirector, SigMemory, SigNetwork, SigTime, SigFeed, SigAmmo, SigAnnouncement, SigReticle, SigSelfOnly };
// Preserve the eight-bit *_parts format. Reticle and self-only have separate keys.
constexpr int kSignalAll = (1 << SigReticle) - 1;
constexpr int kSuiteDefaults = kSignalAll | (1 << SigReticle);
extern int g_signalMask;
extern int g_orbitMask;
extern int g_koiMask;
extern int g_deadPrintMask;
extern bool g_signalSiCount, g_signalMission;
extern bool g_deadPrintSiCount, g_deadPrintMission;
extern bool g_orbitSiCount, g_orbitMission;
extern bool g_koiSiCount, g_koiMission;
inline bool& HudSuiteSiCountFlag(HudSuite suite) {
	if (suite == HudSuite::Koi) return g_koiSiCount;
	if (suite == HudSuite::Orbit) return g_orbitSiCount;
	if (suite == HudSuite::DeadPrint) return g_deadPrintSiCount;
	return g_signalSiCount;
}
inline bool& HudSuiteMissionFlag(HudSuite suite) {
	if (suite == HudSuite::Koi) return g_koiMission;
	if (suite == HudSuite::Orbit) return g_orbitMission;
	if (suite == HudSuite::DeadPrint) return g_deadPrintMission;
	return g_signalMission;
}
inline bool HudSuiteSiCountOn() {
	return g_hudSuite != HudSuite::Off && HudSuiteSiCountFlag(g_hudSuite);
}
inline bool HudSuiteMissionOn() {
	return g_hudSuite != HudSuite::Off && HudSuiteMissionFlag(g_hudSuite);
}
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
