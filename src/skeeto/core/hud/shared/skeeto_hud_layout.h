#pragma once

// Persisted design values. Surface font limits apply after resolution scaling.
constexpr int kHudFontMin = 10;
constexpr int kHudFontMax = 72;
constexpr int kHudFontStep = 2;
constexpr int kHudScaleMin = 50;
constexpr int kHudScaleMax = 200;
constexpr int kHudScaleStep = 5;

// Paint refreshes both percentages from the same screen size. TAB and chapter
// panels may opt in to the raw value independently of the global setting.
extern int g_hudResolutionScalePct;
extern int g_hudResolutionScaleRawPct;
void HudRefreshResolutionScale();
int HudClampScale(int scalePct);
int HudScalePx(int base, int scalePct);
int HudScalePxPanel(int base, int scalePct, bool panelResScale);
void HudClampFont(int* font);
int HudFontPx(int base);
int HudSmLayoutBase(int layoutMain);

void ClampHudAbsCoord(bool abs, int* ox, int* oy, int oxLo, int oxHi);
void ClampHud6(int* align, int* ox, int* oy, int* font, bool abs);
void HudPlacePanel(int sw, int sh, int pw, int ph, int align, int ox, int oy, int* x, int* y);
void HudPlaceAbs(int sw, int sh, int pw, int ph, int ox, int oy, int* x, int* y);

// Finalization persists a relative anchor once. Later draws can clip it to a
// smaller screen without rewriting the stored position. Deltas are pixels.
void HudFinalizePos(bool* abs, int* ox, int* oy, int align, int sw, int sh, int pw, int ph, int* x, int* y);
void HudNudgeAbs(bool* abs, int* ox, int* oy, int align, int dx, int dy);
