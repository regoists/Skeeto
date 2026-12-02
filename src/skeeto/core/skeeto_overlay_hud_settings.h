#pragma once

#include <cstdio>

struct AmmoArcOverlaySettings {
	bool enabled = false;
	int offsetX = 0, offsetY = 0;
	int scale = 100;
	int side = 3;
	bool showText = false;
	int cursorColor = 1;
};

struct ReloadRingOverlaySettings {
	bool enabled = false;
	int offsetX = 0, offsetY = 0;
	int size = 44;
	bool hideCrosshair = true;
	int color = 0;
};

struct FireGateOverlaySettings {
	bool enabled = false;
	int offsetX = 0, offsetY = 0;
	int size = 56;
	int side = 0;
	bool showReload = true, showFire = true;
};

struct OverlayHudSettings {
	AmmoArcOverlaySettings ammo;
	ReloadRingOverlaySettings reload;
	FireGateOverlaySettings fire;
};

struct OverlayHudLoadState {
	bool sawAmmoOffsetX = false;
	bool sawAmmoSide = false;
};

extern OverlayHudSettings g_overlayHudSettings;

void OverlayHudResetSettings();
bool OverlayHudLoadSetting(const char* line, OverlayHudLoadState& pending);
bool OverlayHudMigrateAmmoAnchor(const OverlayHudLoadState& pending);
void OverlayHudClampSettings();
void OverlayHudSaveSettings(FILE* f);
