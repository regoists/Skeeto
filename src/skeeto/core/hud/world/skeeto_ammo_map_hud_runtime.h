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

void ClampAmmoSegHud();
void ClampAmmoGfxHud();

void ClampUpgradeAmmoHud();
