#pragma once

struct UpgradeAmmoHudSettings {
	bool enabled = false;
	bool explosive = true;
	bool incendiary = true;
	bool laser = true;

	bool Any() const { return explosive || incendiary || laser; }
	bool Wanted() const { return enabled && Any(); }
};
extern UpgradeAmmoHudSettings g_upgradeAmmoHud;

struct AmmoGaugeSettings {
	int style = 0;    // 0 off, 1 segments, 3 bar. 2 was retired.
	int position = 3; // Bar above, below, left or right of the crosshair.
	int scale = 100;
};
extern AmmoGaugeSettings g_ammoGauge;

extern bool g_optAmmoHud;
extern bool g_optAmmoHudClipOnly;
extern bool g_optAmmoHudSecClip;
extern bool g_ammoHudAbs;
extern int g_ammoHudOffX, g_ammoHudOffY, g_ammoHudFont, g_ammoHudScale;
extern bool g_ammoSegAbs;    // segment free XY (kept when style==1)
extern int g_ammoSegOffX;    // screen-pixel top-left via HudPlaceAbs
extern int g_ammoSegOffY;
extern bool g_upgradeAmmoHudAbs;
extern int g_upgradeAmmoHudAlign, g_upgradeAmmoHudOffX, g_upgradeAmmoHudOffY, g_upgradeAmmoHudScale;
extern int g_ammoHudLayoutFont;

void ClampAmmoHud();
void ClampAmmoSegHud();
void ApplyAmmoGauge(AmmoGaugeSettings gauge);
void AmmoHudFinishLoad(AmmoGaugeSettings gauge, bool hasLayoutFont);
void AmmoHudAdjustFont(int dir);
void ClampUpgradeAmmoHud();
void AmmoHudResetPos();
void UpgradeAmmoHudResetPos();
void AmmoHudNudgeScreen(int dx, int dy);
void UpgradeAmmoHudNudgeScreen(int dx, int dy);
void AmmoHudPaintHud();
void UpgradeAmmoHudPaint();
void AmmoGfxHudPaint(); // paints active style (Wanted/paint entry)
void HudOverlayAmmoArcPaint();
void HudOverlayReloadRingPaint();
void AmmoSegHudResetPos();
void AmmoSegHudNudgeScreen(int dx, int dy);
