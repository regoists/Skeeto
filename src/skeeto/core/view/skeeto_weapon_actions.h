#pragma once
// Held-weapon actions: ADS (aim down sights) and weapon inspect.
// Single writer: skeeto_weapon_actions.cpp. The menu page reads the settings struct;
// the viewmodel runtime reads the ADS blend/pose on the Paint thread.
#include "view/skeeto_skviewmodel.h"

struct WeaponActionsSettings {
	bool inspect = false;       // skeeto_inspect command
	bool ads = false;           // +skeeto_ads command and viewmodel pose blend
	bool adsToggle = false;     // false: hold to aim, true: press to toggle
	bool adsHideXhair = true;   // hide Skeeto crosshair overlays while aiming
	int adsBlendMs = 140;
	float adsX = -2.5f, adsY = 1.f, adsZ = 1.f, adsPitch = 0.f;
};
extern WeaponActionsSettings g_weaponActions;

enum class WeaponActionsAxis : int { X, Y, Z, Pitch };
extern WeaponActionsAxis g_weaponActionsAxis;

// Paint thread, immediately before ViewModelGamePump. Disabled path is O(1).
void WeaponActionsPump();

// ADS needs the viewmodel Calc hook even when the per-model profile feature is off.
bool WeaponActionsAdsWanted();
// Eased 0..1 blend, valid on the Paint thread only (the Calc hook runs there).
float WeaponActionsAdsBlend();
skviewmodel::Pose WeaponActionsAdsPose(float blend);
bool WeaponActionsHidesXhair();

void SkCmd_AdsDown(int* cmd);
void SkCmd_AdsUp(int* cmd);
void SkCmd_Inspect(int* cmd);

bool WeaponActionsMenuKey(int digit);
const wchar_t* WeaponActionsStatusText();
