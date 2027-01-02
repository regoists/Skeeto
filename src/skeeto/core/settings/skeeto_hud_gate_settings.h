#pragma once
#include "hud/suites/skeeto_hud_suite_ids.h"

constexpr int kHudNudgeMax = 8;
extern int g_hudNudgeStep;
inline int HudPositionStep(bool fast, int largeStep = 32) {
	return fast ? largeStep : g_hudNudgeStep;
}

extern bool g_optHudResolutionScale;
extern bool g_optHudSteamAvatars;
extern bool g_optStockHudSteamAvatars;

bool HudCustomHidden();
// The first thirteen entries are bit positions. The last three represent
// the switches saved outside the component mask.
enum HudSuitePart {
	HudPartKills, HudPartDirector, HudPartMemory, HudPartNetwork, HudPartTime,
	HudPartFeed, HudPartAmmo, HudPartAnnouncement, HudPartReticle, HudPartSelfOnly, HudPartVoice,
	HudPartInteraction, HudPartWorldInteraction, HudPartSiCount, HudPartMission, HudPartMaster
};
// Preserve the eight-bit *_parts format. Newer flags have separate keys.
constexpr int kHudSuitePartsAll = (1 << HudPartReticle) - 1;
constexpr int kHudSuitePartsDefault = kHudSuitePartsAll | (1 << HudPartReticle) | (1 << HudPartVoice)
	| (1 << HudPartInteraction) | (1 << HudPartWorldInteraction);
struct HudSuiteOptions {
	int mask = kHudSuitePartsDefault;
	bool siCount = true, mission = true;
};
struct HudSuiteSettings {
	HudSuite active = HudSuite::Off;
	HudSuiteOptions profiles[int(HudSuite::Count)]{};

	bool Selected(HudSuite suite, HudSuitePart part) const {
		const auto& options = profiles[int(suite)];
		switch (part) {
		case HudPartMaster: return active == suite;
		case HudPartSiCount: return options.siCount;
		case HudPartMission: return options.mission;
		default: return (options.mask & (1 << part)) != 0;
		}
	}
};
extern const HudSuiteSettings& g_hudSuites;
void HudSuiteToggle(HudSuite suite, HudSuitePart part);

inline bool HudSuiteEnabled() { return g_hudSuites.active != HudSuite::Off; }
inline bool HudSuiteSiCountOn() {
	return HudSuiteEnabled() && g_hudSuites.Selected(g_hudSuites.active, HudPartSiCount);
}
inline bool HudSuiteMissionOn() {
	return HudSuiteEnabled() && g_hudSuites.Selected(g_hudSuites.active, HudPartMission);
}
inline bool HudSuitePartEnabled(HudSuitePart part) {
	return HudSuiteEnabled() && g_hudSuites.Selected(g_hudSuites.active, part) && !HudCustomHidden();
}
