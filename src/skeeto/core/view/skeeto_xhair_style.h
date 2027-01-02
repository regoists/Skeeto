#pragma once

#include <cstdio>
#include <cstring>

namespace Gdiplus { class Graphics; }

// Keep label and drawing dependencies private to the renderer.
constexpr int kXhairStyleCount =
#define SKEETO_XHAIR_STYLE(...) 1 +
#include "view/skeeto_xhair_styles.inl"
#undef SKEETO_XHAIR_STYLE
    0;
constexpr int kXhairTpStyleCount = 4;
constexpr int kXhairRingStyleCount = 9;
constexpr int kXhairRingMotionCount = 7;
constexpr int kXhairRingScaleMin = 70;
constexpr int kXhairRingScaleMax = 160;

struct XhairTune { int color, size, length, gap, thick, dot, outline, alpha; };
struct XhairTpTune { int length, gap, thick, dot; };

struct XhairSettings {
	bool enabled = false;
	bool ringEnabled = false;
	bool hideAll = false;
	bool hideOnReach = false;
	bool thirdPersonEnabled = false;
	int ringColor = 1;
	int ringMode = 2;
	int ringAlpha = 70;
	int ringStyle = 0;
	int ringScale = 100;
	int ringMotion = 1;
	bool textureEnabled = false;
	bool textureFullscreen = false;
	int textureSize = 80;
	char textureMaterial[80]{};
	int style = 1;
	int thirdPersonStyle = 0;
	int thirdPersonColor = 2;
	int thirdPersonSize = 100;
};
extern const XhairSettings& g_xhairSettings;
extern bool g_optGunDebugSpread;

struct XhairLoadContext {
	XhairLoadContext();
	XhairTune xhairOldShare;
	bool hadXhairPer = false;
	bool hadXhairOldShare = false;
};

void XhairSettingsLoadBegin();
void XhairSettingsLoadEnd();
void ClampXhair();

// The menu supplies its direction and bounds. Only the style owner edits a
// setting or a tune, and a limit hit is not a new revision.
void XhairToggle(bool XhairSettings::* option);
bool XhairCycle(int XhairSettings::* option, int direction, int count);
bool XhairCycle(int XhairTune::* option, int direction, int count);
bool XhairAdjust(int XhairSettings::* option, int amount, int low, int high);
bool XhairAdjust(int XhairTune::* option, int amount, int low, int high);
const XhairTune& XhairT();
const wchar_t* XhairStyleName();
void XhairResetCurrentStyle();
const XhairTpTune& XhairTpT();
const wchar_t* XhairTpStyleName();
const wchar_t* XhairRingModeName();
int XhairRingAlphaEngine();
bool TexXhairIsVanillaTest(const char* mat);
void TexXhairRememberCurrent();
void TexXhairApplyCurrent();
void TexXhairSelectMaterial(const char* material, int defaultSize);

// A single lock-free publication pairs one preset and its complete tune.
// Sizes are in logical pixels. The renderer supplies its own viewport height.
struct XhairStaticStyle {
	unsigned char index, size, length, gap, dot, alpha;
	unsigned char color : 7, enabled : 1;
	unsigned char thick : 4, outline : 4;
};
XhairStaticStyle XhairReadStaticStyle();

struct XhairDrawing {
	XhairStaticStyle style;
	int height;

	bool operator==(const XhairDrawing& other) const {
		return height == other.height && std::memcmp(&style, &other.style, sizeof(style)) == 0;
	}
	float Scale(int logical, float minimum) const;
	int WindowSize() const;
	void Draw(Gdiplus::Graphics& graphics, float cx, float cy) const;
};
