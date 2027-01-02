#pragma once

// The two visibility switches leave child settings and the vanilla HUD intact.
// Diagnostic pause also suppresses gameplay sampling. Paint owns edge cleanup.
struct HudVisibility {
	bool hideCustom = false;
	bool pauseSampling = false;
};
struct WorldHudDisplay {
	bool hidden = false;
	bool perspective = false;
};

extern const HudVisibility& g_hudVisibility;
extern const WorldHudDisplay& g_worldDisplay;

enum class HudGate { HideCustom, PauseSampling };
enum class WorldHudOption { HideAll, Perspective };
void HudGateSet(HudGate gate, bool on);
void WorldHudSet(WorldHudOption option, bool on);

inline bool WorldHudHidden() {
	return g_worldDisplay.hidden || g_hudVisibility.pauseSampling;
}
