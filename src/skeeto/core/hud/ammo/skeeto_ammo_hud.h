#pragma once

struct AmmoHudSettings {
	bool enabled = false;
	bool clipOnly = false;
	bool secondary = false;
	bool absolute = false;
	int x = 0, y = 0;
	int font = 36, layoutFont = 36, scale = 100;

	bool Wanted() const { return enabled || secondary; }
};

struct UpgradeAmmoHudSettings {
	bool enabled = false;
	bool explosive = true;
	bool incendiary = true;
	bool laser = true;
	bool absolute = false;
	int align = 4, x = 0, y = 0, scale = 100;

	bool Any() const { return explosive || incendiary || laser; }
	bool Wanted() const { return enabled && Any(); }
};

struct AmmoGaugeSettings {
	int style = 0;    // 0 off, 1 segments, 3 bar. 2 was retired.
	int position = 3; // Bar above, below, left or right of the crosshair.
	int scale = 100;
	// Segment positions survive switching to a crosshair bar and back.
	bool absolute = false;
	int x = 0, y = 0;
};

extern const AmmoHudSettings& g_ammoHud;
extern const UpgradeAmmoHudSettings& g_upgradeAmmoHud;
extern const AmmoGaugeSettings& g_ammoGauge;

enum class AmmoHudEdit : unsigned char {
	Toggle, ToggleClipOnly, ToggleSecClip, AdjustScale, AdjustFont, ResetPosition,
};
void AmmoHudApplyEdit(AmmoHudEdit edit, int direction);
void ApplyAmmoGauge(AmmoGaugeSettings gauge);
void UpgradeAmmoHudToggle(bool UpgradeAmmoHudSettings::*option);
void UpgradeAmmoHudAdjustScale(int direction);
void UpgradeAmmoHudResetPos();

void AmmoHudMeasureFonts(int& mainPx, int& smallPx);
void AmmoHudPlace(int sw, int sh, int width, int height, int& x, int& y);
void AmmoSegHudPlace(int sw, int sh, int width, int height, int& x, int& y);
void UpgradeAmmoHudPlace(int sw, int sh, int width, int height, int& x, int& y);
void AmmoSegHudNudgeScreen(int dx, int dy);
void AmmoHudNudgeScreen(int dx, int dy);
void UpgradeAmmoHudNudgeScreen(int dx, int dy);
void AmmoHudPaintHud();
void UpgradeAmmoHudPaint();
void AmmoGfxHudPaint(); // paints active style (Wanted/paint entry)
void HudOverlayAmmoArcPaint();
void HudOverlayReloadRingPaint();
