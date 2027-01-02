#pragma once

// The Paint thread owns the light. Commands and the menu commit one complete
// beam edit at a time. Selection is transient and resets on settings reload.
struct SpotlightColor { int r, g, b; };
constexpr SpotlightColor kSpotlightNatural{235, 240, 230};
constexpr SpotlightColor kSpotlightWarm{255, 218, 170};
constexpr SpotlightColor kSpotlightCool{190, 225, 255};

enum class SpotlightControl { Brightness, Radius, Red, Green, Blue };
struct SpotlightBeam {
	int brightnessPct = 115;
	int radius = 350; // Source units. GPU cost scales sharply with lit area.
	SpotlightColor color = kSpotlightNatural;
};
struct SpotlightSettings {
	bool enabled = false;
	SpotlightControl selected = SpotlightControl::Brightness;
	SpotlightBeam beam;
};
extern const SpotlightSettings& g_spotlight;

constexpr int kSpotlightBrightnessMin = 20;
constexpr int kSpotlightBrightnessMax = 200;
constexpr int kSpotlightBrightnessStep = 5;
constexpr int kSpotlightRadiusMin = 250;
constexpr int kSpotlightRadiusMax = 1200;
constexpr int kSpotlightRadiusStep = 50;

struct SpotlightVisionConfig {
	float verticalOffset;
	float fov;
	float nearZ;
	float farZ;
	float attenuation;
	bool shadowEnabled;
};
constexpr SpotlightVisionConfig kSpotlightVisionCfg = { 96.f, 110.f, 8.f, 650.f, 1.f, false };
constexpr int kSpotlightVisionKey = 0x534B544C;

bool SpotlightVisionNeedsTick();
void SpotlightVisionTick();
void SpotlightVisionToggle();
void SpotlightVisionDestroy();
void SpotlightVisionReset();
void SpotlightVisionSelect(SpotlightControl control);
void SpotlightVisionApply(SpotlightBeam beam);
void SpotlightVisionApplyColor(SpotlightColor color);
void SpotlightVisionAdjustSelected(int delta);
