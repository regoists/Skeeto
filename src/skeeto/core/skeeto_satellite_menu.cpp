#include "skeeto_satellite_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_runtime.h"
#include "skeeto_xhair_palette.h"

static int CycleWrapLocal(int v, int lo, int hi) {
	if (hi <= lo) return lo;
	++v;
	if (v >= hi) v = lo;
	return v;
}

int ControlHudMenuPageCount() {
	return MenuPageCountForItems(SinglePageMenuItemCount(kControlHudMenuItems));
}

int RescueProgressHudMenuPageCount() {
	return MenuPageCountForItems(SinglePageMenuItemCount(kRescueProgressHudMenuItems));
}

int InteractHudMenuPageCount() {
	return MenuPageCountForItems(SinglePageMenuItemCount(kInteractHudMenuItems));
}

bool ControlHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageControlHud) return false;
	if (digit == 0) {
		g_menuPage = 11;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const ControlHudMenuItem* item = SinglePageMenuItemAt(kControlHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case ControlHudMenuAction::Toggle:
		g_capHudSettings.enabled = !g_capHudSettings.enabled;
		break;
	case ControlHudMenuAction::AdjustScale:
		g_capHudSettings.scale = MenuHudScaleCycle(g_capHudSettings.scale, kHudScaleMin, kHudScaleMax, kHudScaleStep);
		g_capHudSettings.scale = HudClampScale(g_capHudSettings.scale);
		break;
	case ControlHudMenuAction::ResetPosition:
		CapHudResetPos();
		break;
	case ControlHudMenuAction::CycleCapHunter:
		g_capHudSettings.colors[0] = CycleWrapLocal(g_capHudSettings.colors[0], 0, kXhairColorCount);
		break;
	case ControlHudMenuAction::CycleCapJockey:
		g_capHudSettings.colors[1] = CycleWrapLocal(g_capHudSettings.colors[1], 0, kXhairColorCount);
		break;
	case ControlHudMenuAction::CycleCapSmoker:
		g_capHudSettings.colors[2] = CycleWrapLocal(g_capHudSettings.colors[2], 0, kXhairColorCount);
		break;
	case ControlHudMenuAction::CycleCapCharger:
		g_capHudSettings.colors[3] = CycleWrapLocal(g_capHudSettings.colors[3], 0, kXhairColorCount);
		break;
	default:
		return false;
	}
	ClampCapHud();
	SaveSettings();
	Log("menu: caphud=%d ox=%d oy=%d font=%d",
		g_capHudSettings.enabled ? 1 : 0, g_capHudSettings.offsetX, g_capHudSettings.offsetY, g_capHudSettings.font);
	EngClientCmd("play buttons/button14");
	return true;
}

bool RescueProgressHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageRescueProgressHud) return false;
	if (digit == 0) {
		g_menuPage = 11;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const PosScaleHudMenuItem* item = SinglePageMenuItemAt(kRescueProgressHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case PosScaleHudMenuAction::Toggle:
		g_optReviveHud = !g_optReviveHud;
		break;
	case PosScaleHudMenuAction::AdjustScale:
		g_revHudScale = MenuHudScaleCycle(g_revHudScale, kHudScaleMin, kHudScaleMax, kHudScaleStep);
		g_revHudScale = HudClampScale(g_revHudScale);
		break;
	case PosScaleHudMenuAction::ResetPosition:
		ReviveHudResetPos();
		break;
	default:
		return false;
	}
	ClampReviveHud();
	SaveSettings();
	Log("menu: revivehud=%d ox=%d oy=%d font=%d",
		g_optReviveHud ? 1 : 0, g_revHudOffX, g_revHudOffY, g_revHudFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool InteractHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageInteractHud) return false;
	if (digit == 0) {
		g_menuPage = 11;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const InteractHudMenuItem* item = SinglePageMenuItemAt(kInteractHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case InteractHudMenuAction::Toggle:
		g_optInteractHud = !g_optInteractHud;
		break;
	case InteractHudMenuAction::AdjustScale:
		g_interactHudScale = MenuHudScaleCycle(g_interactHudScale, kHudScaleMin, kHudScaleMax, kHudScaleStep);
		g_interactHudScale = HudClampScale(g_interactHudScale);
		break;
	case InteractHudMenuAction::ResetPosition:
		InteractHudResetPos();
		break;
	default:
		return false;
	}
	ClampInteractHud();
	SaveSettings();
	Log("menu: interacthud=%d ox=%d oy=%d font=%d scale=%d",
		g_optInteractHud ? 1 : 0, g_interactHudOffX, g_interactHudOffY,
		g_interactHudFont, g_interactHudScale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool SatelliteHudMenuAdjust(int dir) {
	if (g_menuPage == kMenuPageControlHud) {
		if (MenuFontAdjustHeld()) {
			g_capHudSettings.font = ClampAdd(g_capHudSettings.font, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			CapHudInvalidateFont();
			ClampCapHud();
			SaveSettings();
		} else {
			g_capHudSettings.scale = ClampAdd(g_capHudSettings.scale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
			g_capHudSettings.scale = HudClampScale(g_capHudSettings.scale);
			SaveSettings();
		}
		return true;
	}
	if (g_menuPage == kMenuPageRescueProgressHud) {
		if (MenuFontAdjustHeld()) {
			g_revHudFont = ClampAdd(g_revHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
			ReviveHudInvalidateFont();
			ClampReviveHud();
			SaveSettings();
		} else {
			g_revHudScale = ClampAdd(g_revHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
			g_revHudScale = HudClampScale(g_revHudScale);
			SaveSettings();
		}
		return true;
	}
	if (g_menuPage == kMenuPageInteractHud) {
		g_interactHudScale = ClampAdd(g_interactHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_interactHudScale = HudClampScale(g_interactHudScale);
		SaveSettings();
		return true;
	}
	return false;
}