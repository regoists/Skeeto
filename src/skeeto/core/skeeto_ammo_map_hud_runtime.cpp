#include "skeeto_ammo_map_hud_runtime.h"

#include "skeeto_hud.h"
#include "skeeto_surf_helpers.h"

void ClampAmmoSegHud() {
	ClampHudAbsCoord(g_ammoSegAbs, &g_ammoSegOffX, &g_ammoSegOffY, 0, 7680);
}

void ClampAmmoGfxHud() {
	if (g_ammoGfxStyle < 0 || g_ammoGfxStyle > 3 || g_ammoGfxStyle == 2) g_ammoGfxStyle = 0;
	if (g_ammoGfxPos < 0) g_ammoGfxPos = 0;
	if (g_ammoGfxPos > 3) g_ammoGfxPos = 3;
	if (g_ammoGfxScale < 50) g_ammoGfxScale = 50;
	if (g_ammoGfxScale > 200) g_ammoGfxScale = 200;
	ClampAmmoSegHud();
}