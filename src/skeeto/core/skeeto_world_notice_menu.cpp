#include "skeeto_world_notice_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_runtime.h"

int FinaleHudMenuPageCount() {
	return MenuPageCountForItems(SinglePageMenuItemCount(kFinaleHudMenuItems));
}

bool FinaleHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageFinaleHud) return false;
	if (digit == 0) {
		g_menuPage = 11;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const PosScaleHudMenuItem* item = SinglePageMenuItemAt(kFinaleHudMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case PosScaleHudMenuAction::Toggle:
		g_optFinaleRescueHud = !g_optFinaleRescueHud;
		if (!g_optFinaleRescueHud) FinaleRescueHudClear();
		break;
	case PosScaleHudMenuAction::AdjustScale:
		g_finaleHudScale = MenuHudScaleCycle(g_finaleHudScale, kHudScaleMin, kHudScaleMax, kHudScaleStep);
		g_finaleHudScale = HudClampScale(g_finaleHudScale);
		break;
	case PosScaleHudMenuAction::ResetPosition:
		FinaleHudResetPos();
		break;
	default:
		return false;
	}
	ClampFinaleHud();
	SaveSettings();
	Log("menu: finaleHud=%d ox=%d oy=%d font=%d",
		g_optFinaleRescueHud ? 1 : 0, g_finaleHudOffX, g_finaleHudOffY, g_finaleHudFont);
	EngClientCmd("play buttons/button14");
	return true;
}

bool FinaleHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageFinaleHud) return false;
	if (MenuFontAdjustHeld()) {
		g_finaleHudFont = ClampAdd(g_finaleHudFont, dir * kHudFontStep, kHudFontMin, kHudFontMax);
		FinaleHudInvalidateFont();
		ClampFinaleHud();
		SaveSettings();
	} else {
		g_finaleHudScale = ClampAdd(g_finaleHudScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
		g_finaleHudScale = HudClampScale(g_finaleHudScale);
		SaveSettings();
	}
	return true;
}