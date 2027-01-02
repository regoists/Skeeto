#include "menu/pages/skeeto_xhair_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "view/skeeto_xhair_palette.h"
#include "skeeto_version.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "clientux/scan/skeeto_clientux_scan.h"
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

void XhairTpMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageXhairThirdPerson) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::TextXhairTpPage, L"第三人称准星  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::TextXhairTpPageHint, L"    第三人称改用射线定位的静态瞄点，第一人称保留原有准星设置"),
	    MenuHintGap());
	for (int i = MenuRowBegin(kXhairTpMenuItems, g_menuSub); i < MenuRowEnd(kXhairTpMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		const XhairTpMenuItem& item = kXhairTpMenuItems[i];
		MenuRowStyle color = ui.cMuted;
		buf[0] = 0;
		switch (item.action) {
		case XhairTpMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(item.id, item.text), MenuOnOff(g_xhairSettings.thirdPersonEnabled));
			color = MenuToggleStyle(g_xhairSettings.thirdPersonEnabled);
			break;
		case XhairTpMenuAction::CycleStyle:
			swprintf_s(buf, 192, UiText(item.id, item.text), XhairTpStyleName());
			color = ui.cText;
			break;
		case XhairTpMenuAction::CycleColor: {
			const int tc =
			    (g_xhairSettings.thirdPersonColor >= 0 && g_xhairSettings.thirdPersonColor < kXhairColorCount)
			        ? g_xhairSettings.thirdPersonColor
			        : 2;
			swprintf_s(buf, 192, UiText(item.id, item.text), kXhairColorNames[tc]);
			color = kXhairColorRgb[tc];
			break;
		}
		case XhairTpMenuAction::CycleSize:
			swprintf_s(buf, 192, UiText(item.id, item.text), g_xhairSettings.thirdPersonSize);
			color = RGB(180, 220, 255);
			break;
		default:
			break;
		}
		if (item.action != XhairTpMenuAction::Toggle) {
			color = item.action == XhairTpMenuAction::CycleColor
			            ? MenuPreviewLabel(buf, _countof(buf), digit, color.ink)
			            : MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		}
		MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
		ui.Line(y, color, buf);
		y += MenuDesignLineH();
	}
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::TextXhairTpStyleHint, L"    样式与比例参照静态准星：十字 / 十字+点 / 点 / 四角"),
	    MenuHintGap());
	ui.Footer();
}

void XhairHubMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageCrosshairHub) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_2c98cb14, L"切换准星  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kCrosshairHubMenuItems, g_menuSub); i < MenuRowEnd(kCrosshairHubMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kCrosshairHubMenuItems[i].action) {
		case CrosshairHubMenuAction::ToggleHideAll:
			swprintf_s(buf, 192, UiText(UiId::Text_58228105, L"[1] 关闭所有 Skeeto 准星 %s"),
			    MenuOnOff(g_xhairSettings.hideAll));
			rowColor = MenuToggleStyle(g_xhairSettings.hideAll);
			break;
		case CrosshairHubMenuAction::OpenStatic:
			swprintf_s(buf, 192, UiText(UiId::Text_0d802337, L"[2] 静态准星 【进入设置】 %s"),
			    MenuOnOff(g_xhairSettings.enabled));
			break;
		case CrosshairHubMenuAction::OpenRing:
			swprintf_s(buf, 192, UiText(UiId::Text_94fa4530, L"[3] 动态准星 【进入设置】 %s"),
			    MenuOnOff(g_xhairSettings.ringEnabled));
			break;
		case CrosshairHubMenuAction::OpenTexture:
			swprintf_s(buf, 192, UiText(UiId::Text_c1cf0221, L"[4] 贴图准星 【进入设置】 %s"),
			    MenuOnOff(g_xhairSettings.textureEnabled));
			break;
		case CrosshairHubMenuAction::OpenThirdPerson:
			swprintf_s(buf, 192, UiText(UiId::TextXhairTpRow, L"[5] 第三人称准星 【进入设置】 %s"),
			    MenuOnOff(g_xhairSettings.thirdPersonEnabled));
			break;
		case CrosshairHubMenuAction::ToggleHideOnReach:
			swprintf_s(buf, 192, UiText(UiId::XhairHideOnReach, L"[6] 伸手动画时隐藏 Skeeto 准星 %s"),
			    MenuOnOff(g_xhairSettings.hideOnReach));
			rowColor = MenuToggleStyle(g_xhairSettings.hideOnReach);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh;
		switch (kCrosshairHubMenuItems[i].action) {
		case CrosshairHubMenuAction::ToggleHideAll:
			ui.Line(y, RGB(255, 205, 72),
			    UiText(UiId::Text_35c8efd7, L"    不改变三类准星的开关状态；控制台指令：skeeto_xhair_toggle"));
			y += lh;
			break;
		case CrosshairHubMenuAction::OpenStatic:
			ui.Line(y, ui.cMuted, UiText(UiId::Text_bd47adde, L"    外置叠加层瞄准准星"));
			y += lh;
			break;
		case CrosshairHubMenuAction::OpenRing:
			ui.Line(y, ui.cMuted, UiText(UiId::Text_ce05d245, L"    原版圆环与自定义散布准星"));
			y += lh;
			break;
		case CrosshairHubMenuAction::OpenTexture:
			ui.Line(y, ui.cMuted, UiText(UiId::Text_dcd1eede, L"    VTF贴图，兼容工坊 / DIY"));
			y += lh;
			break;
		case CrosshairHubMenuAction::OpenThirdPerson:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::TextXhairTpHint,
			        L"    按 5 进入子页：开关、样式、颜色、大小；与上面的动态准星互相独立"),
			    MenuHintGap());
			break;
		case CrosshairHubMenuAction::ToggleHideOnReach:
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::XhairHideOnReachHint,
			        L"    仅支持引擎自动触发的伸手（捡物、扶起倒地队友）。不支持 Necola/L4N/模组主动检视。结束后约 100ms 恢复。默认关。"),
			    MenuHintGap());
			break;
		default:
			break;
		}
	}
	ui.Footer();
}

void XhairStaticMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageStaticCrosshair) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_ac7558ba, L"静态准星 (%d/%d)  v%s"), g_menuSub + 1,
	    MenuPageSubCount(kMenuPageStaticCrosshair), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	const XhairTune& xt = XhairT();
	for (int i = MenuRowBegin(kStaticCrosshairMenuItems, g_menuSub);
	    i < MenuRowEnd(kStaticCrosshairMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		const StaticCrosshairMenuAction action = kStaticCrosshairMenuItems[i].action;
		MenuRowStyle rowColor = ui.cText;
		switch (action) {
		case StaticCrosshairMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_aed6a59e, L"[1] 静态准星 %s"),
			    MenuOnOff(g_xhairSettings.enabled));
			rowColor = MenuToggleStyle(g_xhairSettings.enabled);
			break;
		case StaticCrosshairMenuAction::CycleStyle:
			swprintf_s(buf, 192, UiText(UiId::Text_011e1a66, L"[2] 样式 【%s】"), XhairStyleName());
			break;
		case StaticCrosshairMenuAction::CycleColor:
			swprintf_s(buf, 192, UiText(UiId::Text_5a9428d1, L"[3] 颜色 【%s】"), kXhairColorNames[xt.color]);
			rowColor = kXhairColorRgb[xt.color];
			break;
		case StaticCrosshairMenuAction::CycleSize:
			swprintf_s(buf, 192, UiText(UiId::Text_5b90cefa, L"[4] 整体大小 【%d%%】"), xt.size);
			rowColor = RGB(180, 220, 255);
			break;
		case StaticCrosshairMenuAction::CycleLength:
			swprintf_s(buf, 192, UiText(UiId::Text_c99fa85b, L"[5] 长度 【%d】"), xt.length);
			break;
		case StaticCrosshairMenuAction::CycleGap:
			swprintf_s(buf, 192, UiText(UiId::Text_b46e7957, L"[6] 间隙 【%d】"), xt.gap);
			break;
		case StaticCrosshairMenuAction::CycleThick:
			swprintf_s(buf, 192, UiText(UiId::Text_0d357998, L"[7] 粗细 【%d】"), xt.thick);
			break;
		case StaticCrosshairMenuAction::CycleDot:
			swprintf_s(buf, 192, UiText(UiId::Text_f653934a, L"[8] 中心点 【%s%d】"),
			    xt.dot <= 0 ? UiText(UiId::Text_e9ec4fe7, L"关 ") : L"", xt.dot);
			break;
		case StaticCrosshairMenuAction::CycleOutline:
			swprintf_s(buf, 192, UiText(UiId::Text_bd3375ef, L"[9] 描边 【%s%d】"),
			    xt.outline <= 0 ? UiText(UiId::Text_e9ec4fe7, L"关 ") : L"", xt.outline);
			break;
		case StaticCrosshairMenuAction::AdjustAlpha:
			swprintf_s(buf, 192, UiText(UiId::Text_7ebc9656, L"[1] 透明度 【%d%%】"), xt.alpha);
			break;
		case StaticCrosshairMenuAction::ResetStyle:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_5e98c394, L"[2] 重置静态准星参数（仅当前样式）"),
			    _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		if (StaticCrosshairAdjustable(action))
			rowColor = action == StaticCrosshairMenuAction::CycleColor
			               ? MenuPreviewLabel(buf, _countof(buf), digit, rowColor.ink)
			               : MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 2;
		if (action == StaticCrosshairMenuAction::Toggle) {
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_f04d3d3e, L"    外置叠加层绘制，用来瞄准，可与其他模块同时开"), MenuHintGap());
			y = SurfWrapDesign(y, RGB(255, 80, 80),
			    UiText(UiId::Text_fcaa5e5d, L"    全屏模式可能不会生效，建议采用无边框窗口游玩"), MenuHintGap());
		} else if (action == StaticCrosshairMenuAction::CycleSize) {
			y = SurfWrapDesign(y, ui.cHint, UiText(UiId::Text_7b43ffd4, L"    会根据游戏分辨率自适应大小"),
			    MenuHintGap());
		}
	}
	ui.Footer();
}

void XhairRingMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageRingCrosshair) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_d83f10f4, L"动态准星  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kRingCrosshairMenuItems, g_menuSub);
	    i < MenuRowEnd(kRingCrosshairMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kRingCrosshairMenuItems[i].action) {
		case RingCrosshairMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_e04e43c1, L"[1] 动态准星 %s"),
			    MenuOnOff(g_xhairSettings.ringEnabled));
			rowColor = MenuToggleStyle(g_xhairSettings.ringEnabled);
			break;
		case RingCrosshairMenuAction::CycleColor: {
			const int rc = (g_xhairSettings.ringColor >= 0 && g_xhairSettings.ringColor < kXhairColorCount)
			                   ? g_xhairSettings.ringColor
			                   : 1;
			swprintf_s(buf, 192, UiText(UiId::Text_8d76a889, L"[3] 颜色 【%s】"), kXhairColorNames[rc]);
			rowColor = kXhairColorRgb[rc];
			break;
		}
		case RingCrosshairMenuAction::CycleMode:
			swprintf_s(buf, 192, UiText(UiId::Text_eed6ce6f, L"[4] 范围 【%s】"), XhairRingModeName());
			break;
		case RingCrosshairMenuAction::CycleAlpha:
			swprintf_s(buf, 192, UiText(UiId::Text_5931784e, L"[5] 透明度 【%d%%】"), g_xhairSettings.ringAlpha);
			rowColor = RGB(180, 220, 255);
			break;
		case RingCrosshairMenuAction::ToggleGunDebugSpread:
			swprintf_s(buf, 192, UiText(UiId::Text_6bcb8876, L"[6] 枪械散布调试 %s"),
			    MenuOnOff(g_optGunDebugSpread));
			rowColor = MenuToggleStyle(g_optGunDebugSpread);
			break;
		case RingCrosshairMenuAction::CycleStyle:
			swprintf_s(buf, 192, UiText(UiId::XhairRingStyle, L"[7] 动态准星样式 【%s】"),
			    kXhairRingStyleNames[g_xhairSettings.ringStyle]);
			break;
		case RingCrosshairMenuAction::AdjustScale:
			swprintf_s(buf, 192, UiText(UiId::XhairRingScale, L"[8] 样式尺寸 【%d%%】"), g_xhairSettings.ringScale);
			break;
		case RingCrosshairMenuAction::CycleMotion:
			swprintf_s(buf, 192, UiText(UiId::XhairRingMotion, L"[9] 动效 【%s】"),
			    kXhairRingMotionNames[g_xhairSettings.ringMotion]);
			break;
		case RingCrosshairMenuAction::OpenCf:
			wcsncpy_s(buf, 192, UiText(UiId::CfXhairEnter, L"[2] CF 动态准星 【进入设置】"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		{
			const RingCrosshairMenuAction ringAction = kRingCrosshairMenuItems[i].action;
			if (RingCrosshairAdjustable(ringAction)) {
				rowColor = ringAction == RingCrosshairMenuAction::CycleColor
				               ? MenuPreviewLabel(buf, _countof(buf), digit, rowColor.ink)
				               : MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			}
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
		switch (kRingCrosshairMenuItems[i].action) {
		case RingCrosshairMenuAction::CycleStyle:
			y = SurfWrapDesign(y - 4, ui.cHint,
			    UiText(UiId::XhairRingStyleHint,
			        L"    支持第一人称和肩后视角。单独开启的第三人称准星优先，缺少散布数据时沿用原版圆环"),
			    MenuHintGap());
			break;
		case RingCrosshairMenuAction::CycleMotion: {
			const wchar_t* hint =
			    g_xhairSettings.ringStyle != 0 && g_xhairSettings.ringMotion >= 3
			        ? UiText(UiId::XhairRingReactiveHint, L"    散布扩大时触发动效，内侧标记始终跟随当前散布")
			        : UiText(UiId::XhairRingMotionHint, L"    尺寸和动效仅影响自定义图形，散布范围不变");
			y = SurfWrapDesign(y - 4, ui.cHint, hint, MenuHintGap());
			break;
		}
		case RingCrosshairMenuAction::ToggleGunDebugSpread:
			y = SurfWrapDesign(y - 4, ui.cHint,
			    UiText(UiId::Text_813fbba1, L"    开枪后在控制台观察 spread / avg / max 输出"), MenuHintGap());
			y = SurfWrapDesign(y, ui.cHint,
			    UiText(UiId::Text_4dc365f8, L"    用于临时测试枪械实际散布，关闭后恢复原值"), MenuHintGap());
			break;
		default:
			break;
		}
	}
	ui.Footer();
}

void XhairTextureMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageTextureCrosshair) return;
	wchar_t buf[192]{};
	swprintf_s(buf, _countof(buf), UiText(UiId::Text_0ab934ba, L"贴图准星  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	const auto current = TexXhairCurrentSelection();
	const auto* none = UiText(UiId::NoSelection, L"未选择");
	int y = SurfWrapDesign(48, ui.cHint,
	    UiText(UiId::Text_266fd4b0, L"    开启后切换分类或样式即可预览。每款准星单独记住大小和铺满设置。"),
	    MenuHintGap());
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kTextureCrosshairMenuItems, g_menuSub);
	    i < MenuRowEnd(kTextureCrosshairMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		const auto& item = kTextureCrosshairMenuItems[i];
		const auto* format = UiText(item.id, item.text);
		MenuRowStyle rowColor = ui.cText;
		switch (item.action) {
		case TextureCrosshairMenuAction::Toggle:
			swprintf_s(buf, _countof(buf), format, MenuOnOff(g_xhairSettings.textureEnabled));
			rowColor = MenuToggleStyle(g_xhairSettings.textureEnabled);
			break;
		case TextureCrosshairMenuAction::CycleGroup:
			swprintf_s(buf, _countof(buf), format,
			    current.name || current.count ? XhairTextureGroupName(current.group) : none);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		case TextureCrosshairMenuAction::CycleMaterial: {
			wchar_t name[80]{}, style[96]{};
			if (current.name) MultiByteToWideChar(CP_UTF8, 0, current.name, -1, name, _countof(name));
			if (current.index >= 0)
				swprintf_s(style, _countof(style), L"%d/%d  %s", current.index + 1, current.count, name);
			swprintf_s(buf, _countof(buf), format, style[0] ? style : name[0] ? name : none);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			break;
		}
		case TextureCrosshairMenuAction::CycleSize:
			if (g_xhairSettings.textureFullscreen) {
				wcsncpy_s(buf, UiText(UiId::Text_f80f9008, L"[4] 大小 【全屏时无效】"), _TRUNCATE);
				rowColor = ui.cMuted;
			} else {
				swprintf_s(buf, _countof(buf), format, g_xhairSettings.textureSize);
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, ui.cAdjust);
			}
			break;
		case TextureCrosshairMenuAction::ToggleFullScreen:
			swprintf_s(buf, _countof(buf), format, MenuOnOff(g_xhairSettings.textureFullscreen));
			rowColor =
			    g_xhairSettings.textureEnabled ? MenuToggleStyle(g_xhairSettings.textureFullscreen) : ui.cMuted;
			break;
		default:
			continue;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += lh + 4;
	}
	SurfWrapDesign(y, ui.cMuted,
	    UiText(UiId::Text_eda9d43f,
	        L"    自定义 VMT/VTF 放入 materials/skeeto/xhair/，支持松散文件或 VPK。其他准星可与贴图叠加。"),
	    MenuHintGap());
	ui.Footer();
}
