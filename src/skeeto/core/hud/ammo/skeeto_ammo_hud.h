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

extern bool g_optAmmoHud;
extern bool g_optAmmoHudClipOnly;
extern bool g_optAmmoHudSecClip;
extern bool g_ammoHudAbs;
extern int g_ammoHudOffX, g_ammoHudOffY, g_ammoHudFont, g_ammoHudScale;
extern int g_ammoGfxStyle;   // 0 off / 1 segments / 3 straight bar; 2 is retired
extern int g_ammoGfxPos;     // arc/bar: 0 up / 1 down / 2 left / 3 right (default 3)
extern int g_ammoGfxScale;   // 50-200 shared size
extern bool g_ammoSegAbs;    // segment free XY (kept when style==1)
extern int g_ammoSegOffX;    // screen-pixel top-left via HudPlaceAbs
extern int g_ammoSegOffY;
extern bool g_upgradeAmmoHudAbs;
extern int g_upgradeAmmoHudAlign, g_upgradeAmmoHudOffX, g_upgradeAmmoHudOffY, g_upgradeAmmoHudScale;
extern int g_ammoHudLayoutFont;

void ClampAmmoHud();
void ClampAmmoSegHud();
void ClampAmmoGfxHud();
void ClampUpgradeAmmoHud();
void AmmoHudResetPos();
void UpgradeAmmoHudResetPos();
void AmmoHudNudgeScreen(int dx, int dy);
void UpgradeAmmoHudNudgeScreen(int dx, int dy);
void AmmoHudPaintHud();
void UpgradeAmmoHudPaint();
void AmmoGfxHudPaint(); // paints active style (Wanted/paint entry)
void AmmoSegHudResetPos();
void AmmoSegHudNudgeScreen(int dx, int dy);
