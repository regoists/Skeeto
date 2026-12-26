#pragma once
#include "hud/suites/skeeto_hud_suite_ids.h"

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
// Components every suite offers. Each suite keeps its own mask and switches.
enum HudSuitePart { HudPartKills, HudPartDirector, HudPartMemory, HudPartNetwork, HudPartTime,
	HudPartFeed, HudPartAmmo, HudPartAnnouncement, HudPartReticle, HudPartSelfOnly, HudPartVoice,
	HudPartInteraction, HudPartWorldInteraction };
// Preserve the eight-bit *_parts format. Newer flags have separate keys.
constexpr int kHudSuitePartsAll = (1 << HudPartReticle) - 1;
constexpr int kHudSuitePartsDefault = kHudSuitePartsAll | (1 << HudPartReticle) | (1 << HudPartVoice)
	| (1 << HudPartInteraction) | (1 << HudPartWorldInteraction);
struct HudSuiteOptions {
	int mask = kHudSuitePartsDefault;
	bool siCount = true, mission = true;
};
// Indexed by HudSuite; Off shares SIGNAL's entry for menu reads.
extern HudSuiteOptions g_hudSuiteOptions[int(HudSuite::Count)];
inline HudSuiteOptions& HudSuiteOption(HudSuite suite) {
	return g_hudSuiteOptions[int(suite == HudSuite::Off ? HudSuite::Signal : suite)];
}
inline bool& HudSuiteSiCountFlag(HudSuite suite) { return HudSuiteOption(suite).siCount; }
inline bool& HudSuiteMissionFlag(HudSuite suite) { return HudSuiteOption(suite).mission; }
inline bool HudSuiteSiCountOn() {
	return g_hudSuite != HudSuite::Off && HudSuiteSiCountFlag(g_hudSuite);
}
inline bool HudSuiteMissionOn() {
	return g_hudSuite != HudSuite::Off && HudSuiteMissionFlag(g_hudSuite);
}
inline int& HudSuiteMask(HudSuite suite) { return HudSuiteOption(suite).mask; }
inline bool HudSuiteEnabled() { return g_hudSuite != HudSuite::Off; }
inline bool HudSuitePartEnabled(HudSuitePart part) {
	return HudSuiteEnabled() && (HudSuiteMask(g_hudSuite) & (1 << part)) && !HudCustomHidden();
}
