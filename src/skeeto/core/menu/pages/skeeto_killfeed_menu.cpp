#include "menu/pages/skeeto_killfeed_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "shared/skeeto_runtime.h"

int KillFeedMenuPageCount() {
	return MenuPageCountForItems(SinglePageMenuItemCount(kKillFeedMenuItems));
}

bool KillFeedHudMenuKey(int digit) {
	if (g_menuPage != kMenuPageKillFeed) return false;
	if (digit == 0) {
		g_menuPage = 11;
		EngClientCmd("play buttons/button11");
		return true;
	}
	const KillFeedMenuItem* item = SinglePageMenuItemAt(kKillFeedMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case KillFeedMenuAction::Toggle:
		g_optKillFeed = !g_optKillFeed;
		if (!g_optKillFeed) KillFeedClear();
		g_killFeedRecordGaveUp = false;
		g_killFeedRecordTries = 0;
		g_killFeedRecordSearchAt = 0;
		break;
	case KillFeedMenuAction::AdjustScale:
		g_killFeedScale = MenuHudScaleCycle(g_killFeedScale, kHudScaleMin, kHudScaleMax, kHudScaleStep);
		g_killFeedScale = HudClampScale(g_killFeedScale);
		break;
	case KillFeedMenuAction::ResetPosition:
		KillFeedResetPos();
		break;
	case KillFeedMenuAction::CycleSiLang:
		g_killFeedSiLang = (g_killFeedSiLang + 1) % 3;
		break;
	case KillFeedMenuAction::CycleSide:
		g_killFeedSide = g_killFeedSide ? 0 : 1;
		break;
	case KillFeedMenuAction::CycleStyle:
		g_optKillFeedStyle = g_optKillFeedStyle ? 0 : 1;
		KillFeedClear();
		break;
	case KillFeedMenuAction::CycleIconStyle:
		if (g_optKillFeedStyle == 1) return false;
		g_killFeedIconStyle = (g_killFeedIconStyle + 1) % 3;
		break;
	default:
		return false;
	}
	ClampKillFeed();
	SaveSettings();
	Log("menu: killFeed=%d style=%d lang=%d side=%d iconStyle=%d ox=%d oy=%d scale=%d",
		g_optKillFeed ? 1 : 0, g_optKillFeedStyle, g_killFeedSiLang, g_killFeedSide, g_killFeedIconStyle,
		g_killFeedOffX, g_killFeedOffY, g_killFeedScale);
	EngClientCmd("play buttons/button14");
	return true;
}

bool KillFeedHudMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageKillFeed) return false;
	g_killFeedScale = ClampAdd(g_killFeedScale, dir * kHudScaleStep, kHudScaleMin, kHudScaleMax);
	g_killFeedScale = HudClampScale(g_killFeedScale);
	SaveSettings();
	return true;
}