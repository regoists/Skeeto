#include "menu/pages/skeeto_xhair_menu.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "view/skeeto_xhair_engine.h"
#include "view/skeeto_xhair_runtime.h"
#include "clientux/system/skeeto_force_cvars.h"

static void XhairToggleHideOnReachFromMenu() {
	XhairToggle(&XhairSettings::hideOnReach);
	XhairOnReachSettingChanged();
	SaveSettings();
	Log("menu: xhairHideOnReach=%d", g_xhairSettings.hideOnReach ? 1 : 0);
}

static void MenuAdjustStaticCrosshair(int dir) {
	if (!g_menuVisible || g_menuPage != kMenuPageStaticCrosshair) return;
	const auto* item = StaticCrosshairMenuItemAt(g_menuSub, MenuChoiceDigit());
	if (!item) return;
	const int step = dir < 0 ? -1 : 1;
	bool changed = false;
	switch (item->action) {
	case StaticCrosshairMenuAction::CycleStyle:
		changed = XhairCycle(&XhairSettings::style, step, kXhairStyleCount);
		break;
	case StaticCrosshairMenuAction::CycleColor:
		changed = XhairCycle(&XhairTune::color, step, kXhairColorCount);
		break;
	case StaticCrosshairMenuAction::CycleSize:
		changed = XhairAdjust(&XhairTune::size, step * 10, 50, 200);
		break;
	case StaticCrosshairMenuAction::CycleLength:
		changed = XhairAdjust(&XhairTune::length, step, 2, 24);
		break;
	case StaticCrosshairMenuAction::CycleGap:
		changed = XhairAdjust(&XhairTune::gap, step, 0, 16);
		break;
	case StaticCrosshairMenuAction::CycleThick:
		changed = XhairAdjust(&XhairTune::thick, step, 1, 8);
		break;
	case StaticCrosshairMenuAction::CycleDot:
		changed = XhairAdjust(&XhairTune::dot, step, 0, 12);
		break;
	case StaticCrosshairMenuAction::CycleOutline:
		changed = XhairAdjust(&XhairTune::outline, step, 0, 4);
		break;
	case StaticCrosshairMenuAction::AdjustAlpha:
		changed = XhairAdjust(&XhairTune::alpha, step * 10, 10, 100);
		break;
	default:
		return;
	}
	if (!changed) return;
	SaveSettings();
	XhairNotifyChanged();
	XhairTick();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustRingCrosshair(int dir) {
	if (!g_menuVisible || g_menuPage != kMenuPageRingCrosshair) return;
	const auto* item = MenuRowAt(kRingCrosshairMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item) return;
	const int step = dir < 0 ? -1 : 1;
	bool changed = false;
	switch (item->action) {
	case RingCrosshairMenuAction::CycleColor:
		changed = XhairCycle(&XhairSettings::ringColor, step, kXhairColorCount);
		break;
	case RingCrosshairMenuAction::CycleMode:
		changed = XhairAdjust(&XhairSettings::ringMode, g_xhairSettings.ringMode == 0 ? 2 : -2, 0, 2);
		break;
	case RingCrosshairMenuAction::CycleAlpha:
		changed = XhairAdjust(&XhairSettings::ringAlpha, step * 10, 10, 100);
		break;
	case RingCrosshairMenuAction::CycleStyle:
		changed = XhairCycle(&XhairSettings::ringStyle, step, kXhairRingStyleCount);
		break;
	case RingCrosshairMenuAction::AdjustScale:
		changed = XhairAdjust(&XhairSettings::ringScale, step * 10, kXhairRingScaleMin, kXhairRingScaleMax);
		break;
	case RingCrosshairMenuAction::CycleMotion:
		changed = XhairCycle(&XhairSettings::ringMotion, step, kXhairRingMotionCount);
		break;
	default:
		return;
	}
	if (!changed) return;
	const bool artOnly = item->action == RingCrosshairMenuAction::AdjustScale || item->action == RingCrosshairMenuAction::CycleMotion;
	if (!artOnly) XhairEngineInvalidate();
	SaveSettings();
	if (!artOnly) XhairTick();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustTextureCrosshair(int dir) {
	if (!g_menuVisible || g_menuPage != kMenuPageTextureCrosshair) return;
	const auto* item = MenuRowAt(kTextureCrosshairMenuItems, g_menuSub, MenuChoiceDigit());
	if (!item) return;
	const int step = dir < 0 ? -1 : 1;
	switch (item->action) {
	case TextureCrosshairMenuAction::CycleGroup:
	case TextureCrosshairMenuAction::CycleMaterial:
		if (!TexXhairCycle(item->action == TextureCrosshairMenuAction::CycleGroup, step)) {
			EngClientCmd("play buttons/button10");
			return;
		}
		Log("menu: xhairTexMat=%s size=%d full=%d", g_xhairSettings.textureMaterial,
			g_xhairSettings.textureSize, g_xhairSettings.textureFullscreen ? 1 : 0);
		break;
	case TextureCrosshairMenuAction::CycleSize: {
		if (g_xhairSettings.textureFullscreen) return;
		if (!XhairAdjust(&XhairSettings::textureSize, step * kTexXhairSizeStep, kTexXhairSizeMin, kTexXhairSizeMax)) return;
		Log("menu: xhairTexSize=%d", g_xhairSettings.textureSize);
		break;
	}
	default:
		return;
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

static void MenuAdjustThirdPersonCrosshair(int dir) {
	if (!g_menuVisible || g_menuPage != kMenuPageXhairThirdPerson) return;
	const auto* item = XhairTpMenuItemAt(g_menuSub, MenuChoiceDigit());
	if (!item) return;
	const int step = dir < 0 ? -1 : 1;
	bool changed = false;
	switch (item->action) {
	case XhairTpMenuAction::CycleStyle:
		changed = XhairCycle(&XhairSettings::thirdPersonStyle, step, kXhairTpStyleCount);
		break;
	case XhairTpMenuAction::CycleColor:
		changed = XhairCycle(&XhairSettings::thirdPersonColor, step, kXhairColorCount);
		break;
	case XhairTpMenuAction::CycleSize:
		changed = XhairAdjust(&XhairSettings::thirdPersonSize, step * 10, 60, 320);
		break;
	default:
		return;
	}
	if (!changed) return;
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

bool XhairMenuAdjust(int dir) {
	if (g_menuPage == kMenuPageStaticCrosshair) { MenuAdjustStaticCrosshair(dir); return true; }
	if (g_menuPage == kMenuPageRingCrosshair) { MenuAdjustRingCrosshair(dir); return true; }
	if (g_menuPage == kMenuPageTextureCrosshair) { MenuAdjustTextureCrosshair(dir); return true; }
	if (g_menuPage == kMenuPageXhairThirdPerson) { MenuAdjustThirdPersonCrosshair(dir); return true; }
	return false;
}

bool XhairMenuKey(int digit) {
	if (g_menuPage == kMenuPageCrosshairHub) {
	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const CrosshairHubMenuItem* item = MenuRowAt(kCrosshairHubMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case CrosshairHubMenuAction::ToggleHideAll:
		XhairToggle(&XhairSettings::hideAll);
		SaveSettings();
		XhairNotifyChanged();
		XhairTick();
		Log("menu: hideAllXhair=%d", g_xhairSettings.hideAll ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	case CrosshairHubMenuAction::OpenStatic:
		MenuNavigate(kMenuPageStaticCrosshair);
		EngClientCmd("play buttons/button14");
		return true;
	case CrosshairHubMenuAction::OpenRing:
		MenuNavigate(kMenuPageRingCrosshair);
		EngClientCmd("play buttons/button14");
		return true;
	case CrosshairHubMenuAction::OpenTexture:
		MenuNavigate(kMenuPageTextureCrosshair);
		TexXhairRefreshList();
		EngClientCmd("play buttons/button14");
		return true;
	case CrosshairHubMenuAction::OpenThirdPerson:
		MenuNavigate(kMenuPageXhairThirdPerson);
		EngClientCmd("play buttons/button14");
		return true;
	case CrosshairHubMenuAction::ToggleHideOnReach:
		XhairToggleHideOnReachFromMenu();
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return true;
	}
		return true;
	}
	if (g_menuPage == kMenuPageStaticCrosshair) {
	if (digit == 0) {
		MenuNavigate(kMenuPageCrosshairHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const StaticCrosshairMenuItem* item = StaticCrosshairMenuItemAt(g_menuSub, digit);
	if (!item) return false;
	if (StaticCrosshairAdjustable(item->action)) {
		return MenuSelectChoice(digit);
	}
	switch (item->action) {
	case StaticCrosshairMenuAction::Toggle:
		XhairToggle(&XhairSettings::enabled);
		XhairEngineInvalidate();
		Log("menu: xhair=%d", g_xhairSettings.enabled ? 1 : 0);
		break;
	case StaticCrosshairMenuAction::ResetStyle:
		XhairResetCurrentStyle();
		Log("menu: xhair reset style=%d", g_xhairSettings.style);
		break;
	default:
		return true;
	}
	SaveSettings();
	XhairNotifyChanged();
	XhairTick();
	EngClientCmd("play buttons/button14");
	return true;
		return true;
	}
	if (g_menuPage == kMenuPageRingCrosshair) {
	if (digit == 0) {
		MenuNavigate(kMenuPageCrosshairHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const RingCrosshairMenuItem* item = MenuRowAt(kRingCrosshairMenuItems, g_menuSub, digit);
	if (!item) return false;
	if (RingCrosshairAdjustable(item->action)) {
		return MenuSelectChoice(digit);
	}
	switch (item->action) {
	case RingCrosshairMenuAction::Toggle:
		XhairToggle(&XhairSettings::ringEnabled);
		XhairEngineInvalidate();
		Log("menu: xhairRing=%d", g_xhairSettings.ringEnabled ? 1 : 0);
		break;
	case RingCrosshairMenuAction::ToggleGunDebugSpread:
		g_optGunDebugSpread = !g_optGunDebugSpread;
		ClientUxApplyForceCvars(true);
		Log("menu: gunDebugSpread=%d local=%d",
			g_optGunDebugSpread ? 1 : 0, EngLocal());
		break;
	case RingCrosshairMenuAction::OpenCf:
		MenuNavigate(kMenuPageCfCrosshair);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return true;
	}
	SaveSettings();
	XhairTick();
	EngClientCmd("play buttons/button14");
	return true;
		return true;
	}
	if (g_menuPage == kMenuPageTextureCrosshair) {
	if (digit == 0) {
		MenuNavigate(kMenuPageCrosshairHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const TextureCrosshairMenuItem* item = MenuRowAt(kTextureCrosshairMenuItems, g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case TextureCrosshairMenuAction::Toggle:
		XhairToggle(&XhairSettings::textureEnabled);
		if (g_xhairSettings.textureEnabled) {
			TexXhairClearRetry();
			TexXhairRefreshList();
			TexXhairPickCurrent();
		}
		SaveSettings();
		Log("menu: xhairTex=%d mat=%s size=%d", g_xhairSettings.textureEnabled ? 1 : 0,
			g_xhairSettings.textureMaterial[0] ? g_xhairSettings.textureMaterial : "-", g_xhairSettings.textureSize);
		EngClientCmd("play buttons/button14");
		return true;
	case TextureCrosshairMenuAction::CycleGroup:
	case TextureCrosshairMenuAction::CycleMaterial:
		return MenuSelectChoice(digit);
	case TextureCrosshairMenuAction::ToggleFullScreen:
		XhairToggle(&XhairSettings::textureFullscreen);
		SaveSettings();
		Log("menu: xhairTexFull=%d", g_xhairSettings.textureFullscreen ? 1 : 0);
		EngClientCmd("play buttons/button14");
		return true;
	case TextureCrosshairMenuAction::CycleSize:
		return g_xhairSettings.textureFullscreen ? true : MenuSelectChoice(digit);
	default:
		return true;
	}
		return true;
	}
	if (g_menuPage == kMenuPageXhairThirdPerson) {
	if (digit == 0) {
		MenuNavigate(kMenuPageCrosshairHub);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const XhairTpMenuItem* item = XhairTpMenuItemAt(g_menuSub, digit);
	if (!item) return false;
	switch (item->action) {
	case XhairTpMenuAction::Toggle:
		XhairToggle(&XhairSettings::thirdPersonEnabled);
		XhairEngineInvalidate();
		Log("menu: xhairThirdPersonFix=%d", g_xhairSettings.thirdPersonEnabled ? 1 : 0);
		break;
	case XhairTpMenuAction::CycleStyle:
	case XhairTpMenuAction::CycleColor:
	case XhairTpMenuAction::CycleSize:
		return MenuSelectChoice(digit);
	}
	SaveSettings();
	EngClientCmd("play buttons/button14");
	return true;
		return true;
	}
	return false;
}
