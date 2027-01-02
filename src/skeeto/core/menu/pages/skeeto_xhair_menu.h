#pragma once
#include "clientux/scan/skeeto_clientux_scan.h"
#include "menu/shell/skeeto_menu_page.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/crosshair.generated.h"
#include "skeeto_version.generated.h"
#include "view/skeeto_xhair_palette.h"
#include "view/skeeto_xhair_style.h"
#include "view/skeeto_xhair_texture.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include <Windows.h>

enum class CrosshairHubMenuAction : unsigned char {
	ToggleHideAll, OpenStatic, OpenRing, OpenTexture, OpenThirdPerson, ToggleHideOnReach,
};
struct CrosshairHubMenuItem { CrosshairHubMenuAction action; };
static constexpr CrosshairHubMenuItem kCrosshairHubMenuItems[] = {
	{CrosshairHubMenuAction::ToggleHideAll}, {CrosshairHubMenuAction::OpenStatic},
	{CrosshairHubMenuAction::OpenRing}, {CrosshairHubMenuAction::OpenTexture},
	{CrosshairHubMenuAction::OpenThirdPerson}, {CrosshairHubMenuAction::ToggleHideOnReach},
};
enum class StaticCrosshairMenuAction : unsigned char {
	Toggle, CycleStyle, CycleColor, CycleSize, CycleLength, CycleGap, CycleThick, CycleDot, CycleOutline,
	ResetStyle, AdjustAlpha,
};
struct StaticCrosshairMenuItem { StaticCrosshairMenuAction action; };
static constexpr StaticCrosshairMenuItem kStaticCrosshairMenuItems[] = {
	{StaticCrosshairMenuAction::Toggle}, {StaticCrosshairMenuAction::CycleStyle},
	{StaticCrosshairMenuAction::CycleColor}, {StaticCrosshairMenuAction::CycleSize},
	{StaticCrosshairMenuAction::CycleLength}, {StaticCrosshairMenuAction::CycleGap},
	{StaticCrosshairMenuAction::CycleThick}, {StaticCrosshairMenuAction::CycleDot},
	{StaticCrosshairMenuAction::CycleOutline},
	{StaticCrosshairMenuAction::AdjustAlpha}, {StaticCrosshairMenuAction::ResetStyle},
};
static constexpr bool StaticCrosshairAdjustable(StaticCrosshairMenuAction action) {
	return action != StaticCrosshairMenuAction::Toggle && action != StaticCrosshairMenuAction::ResetStyle;
}
static const StaticCrosshairMenuItem* StaticCrosshairMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kStaticCrosshairMenuItems, subpage, digit);
}
enum class RingCrosshairMenuAction : unsigned char {
	Toggle, CycleColor, CycleMode, CycleAlpha, ToggleGunDebugSpread, OpenCf, CycleStyle, AdjustScale, CycleMotion,
};
struct RingCrosshairMenuItem { RingCrosshairMenuAction action; };
static constexpr RingCrosshairMenuItem kRingCrosshairMenuItems[] = {
	{RingCrosshairMenuAction::Toggle}, {RingCrosshairMenuAction::OpenCf},
	{RingCrosshairMenuAction::CycleColor}, {RingCrosshairMenuAction::CycleMode},
	{RingCrosshairMenuAction::CycleAlpha}, {RingCrosshairMenuAction::ToggleGunDebugSpread},
	{RingCrosshairMenuAction::CycleStyle}, {RingCrosshairMenuAction::AdjustScale}, {RingCrosshairMenuAction::CycleMotion},
};
static constexpr bool RingCrosshairAdjustable(RingCrosshairMenuAction action) {
	return action == RingCrosshairMenuAction::CycleColor || action == RingCrosshairMenuAction::CycleMode
		|| action == RingCrosshairMenuAction::CycleAlpha || action == RingCrosshairMenuAction::CycleStyle
		|| action == RingCrosshairMenuAction::AdjustScale || action == RingCrosshairMenuAction::CycleMotion;
}
static constexpr UiTextList<kXhairRingStyleCount> kXhairRingStyleNames = {{
	{UiId::XhairRingClassic, L"原版圆环"},
	{UiId::XhairRingOrbit, L"星轨"},
	{UiId::XhairRingViewfinder, L"取景框"},
	{UiId::XhairRingLotus, L"莲华"},
	{UiId::XhairRingPrism, L"棱镜"},
	{UiId::XhairRingRazor, L"回刃"},
	{UiId::XhairRingPulse, L"脉冲"},
	{UiId::XhairRingRime, L"霜星"},
	{UiId::XhairRingCorona, L"日冕"}
}};
static constexpr UiTextList<kXhairRingMotionCount> kXhairRingMotionNames = {{
	{UiId::XhairRingSpreadOnly, L"仅收放"},
	{UiId::XhairRingAdaptive, L"随散布旋转"},
	{UiId::XhairRingContinuous, L"持续旋转"},
	{UiId::XhairRingRecoil, L"机械回弹"},
	{UiId::XhairRingWings, L"双翼开合"},
	{UiId::XhairRingGlint, L"晶面流光"},
	{UiId::XhairRingEcho, L"扩散余波"}
}};
enum class TextureCrosshairMenuAction : unsigned char { Toggle, CycleGroup, CycleMaterial, CycleSize, ToggleFullScreen };
struct TextureCrosshairMenuItem { UiToken id; const wchar_t* text; TextureCrosshairMenuAction action; };
static constexpr TextureCrosshairMenuItem kTextureCrosshairMenuItems[] = {
	{UiId::Text_ff458f9b, L"[1] 贴图准星 %s", TextureCrosshairMenuAction::Toggle},
	{UiId::XhairTexGroup, L"[2] 分类 【%s】", TextureCrosshairMenuAction::CycleGroup},
	{UiId::Text_d6fc9a3e, L"[3] 样式 【%s】", TextureCrosshairMenuAction::CycleMaterial},
	{UiId::Text_8e0efa9b, L"[4] 大小 【%d px】", TextureCrosshairMenuAction::CycleSize},
	{UiId::Text_90ff8d18, L"[5] 铺满屏幕 %s", TextureCrosshairMenuAction::ToggleFullScreen},
};
enum class XhairTpMenuAction : unsigned char { Toggle, CycleStyle, CycleColor, CycleSize };
struct XhairTpMenuItem { UiToken id; const wchar_t* text; XhairTpMenuAction action; };
static constexpr XhairTpMenuItem kXhairTpMenuItems[] = {
	{UiId::TextXhairTpToggle, L"[1] 第三人称准星 %s", XhairTpMenuAction::Toggle},
	{UiId::TextXhairTpStyleSub, L"[2] 样式 【%s】", XhairTpMenuAction::CycleStyle},
	{UiId::TextXhairTpColorSub, L"[3] 颜色 【%s】", XhairTpMenuAction::CycleColor},
	{UiId::TextXhairTpSizeSub, L"[4] 大小 【%d%%】", XhairTpMenuAction::CycleSize},
};
static const XhairTpMenuItem* XhairTpMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kXhairTpMenuItems, subpage, digit);
}

bool XhairMenuKey(int digit);
bool XhairMenuAdjust(int dir);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void XhairHubMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageCrosshairHub) return;
	wchar_t buf[192]{};
swprintf_s(buf, 192, UiText(UiId::Text_2c98cb14, L"切换准星  v%s"), SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
const int lh = MenuDesignLineH();
for (int i = MenuRowBegin(kCrosshairHubMenuItems, g_menuSub); i < MenuRowEnd(kCrosshairHubMenuItems, g_menuSub); ++i) {
	const int digit = MenuRowDigit(i);
	MenuRowStyle rowColor = cText;
	switch (kCrosshairHubMenuItems[i].action) {
	case CrosshairHubMenuAction::ToggleHideAll:
		swprintf_s(buf, 192, UiText(UiId::Text_58228105, L"[1] 关闭所有 Skeeto 准星 %s"), onoff(g_xhairSettings.hideAll));
		rowColor = col(g_xhairSettings.hideAll);
		break;
	case CrosshairHubMenuAction::OpenStatic:
		swprintf_s(buf, 192, UiText(UiId::Text_0d802337, L"[2] 静态准星 【进入设置】 %s"), onoff(g_xhairSettings.enabled));
		break;
	case CrosshairHubMenuAction::OpenRing:
		swprintf_s(buf, 192, UiText(UiId::Text_94fa4530, L"[3] 动态准星 【进入设置】 %s"), onoff(g_xhairSettings.ringEnabled));
		break;
	case CrosshairHubMenuAction::OpenTexture:
		swprintf_s(buf, 192, UiText(UiId::Text_c1cf0221, L"[4] 贴图准星 【进入设置】 %s"), onoff(g_xhairSettings.textureEnabled));
		break;
	case CrosshairHubMenuAction::OpenThirdPerson:
		swprintf_s(buf, 192, UiText(UiId::TextXhairTpRow, L"[5] 第三人称准星 【进入设置】 %s"), onoff(g_xhairSettings.thirdPersonEnabled));
		break;
	case CrosshairHubMenuAction::ToggleHideOnReach:
		swprintf_s(buf, 192, UiText(UiId::XhairHideOnReach, L"[6] 伸手动画时隐藏 Skeeto 准星 %s"), onoff(g_xhairSettings.hideOnReach));
		rowColor = col(g_xhairSettings.hideOnReach);
		break;
	default:
		buf[0] = L'\0';
		rowColor = cMuted;
		break;
	}
	MenuRenumberItem(buf, _countof(buf), digit);
	line(y, rowColor, buf);
	y += lh;
	switch (kCrosshairHubMenuItems[i].action) {
	case CrosshairHubMenuAction::ToggleHideAll:
		line(y, RGB(255, 205, 72), UiText(UiId::Text_35c8efd7, L"    不改变三类准星的开关状态；控制台指令：skeeto_xhair_toggle"));
		y += lh;
		break;
	case CrosshairHubMenuAction::OpenStatic:
		line(y, cMuted, UiText(UiId::Text_bd47adde, L"    外置叠加层瞄准准星"));
		y += lh;
		break;
	case CrosshairHubMenuAction::OpenRing:
		line(y, cMuted, UiText(UiId::Text_ce05d245, L"    原版圆环与自定义散布准星"));
		y += lh;
		break;
	case CrosshairHubMenuAction::OpenTexture:
		line(y, cMuted, UiText(UiId::Text_dcd1eede, L"    VTF贴图，兼容工坊 / DIY"));
		y += lh;
		break;
	case CrosshairHubMenuAction::OpenThirdPerson:
		y = SurfWrapDesign(y, cHint, UiText(UiId::TextXhairTpHint, L"    按 5 进入子页：开关、样式、颜色、大小；与上面的动态准星互相独立"), MenuHintGap());
		break;
	case CrosshairHubMenuAction::ToggleHideOnReach:
		y = SurfWrapDesign(y, cHint, UiText(UiId::XhairHideOnReachHint, L"    仅支持引擎自动触发的伸手（捡物、扶起倒地队友）。不支持 Necola/L4N/模组主动检视。结束后约 100ms 恢复。默认关。"), MenuHintGap());
		break;
	default:
		break;
	}
}
footerNav();

}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void XhairStaticMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
	OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageStaticCrosshair) return;
	wchar_t buf[192]{};
swprintf_s(buf, 192, UiText(UiId::Text_ac7558ba, L"静态准星 (%d/%d)  v%s"),
	g_menuSub + 1, MenuPageSubCount(kMenuPageStaticCrosshair), SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
const int lh = MenuDesignLineH();
const XhairTune& xt = XhairT();
for (int i = MenuRowBegin(kStaticCrosshairMenuItems, g_menuSub); i < MenuRowEnd(kStaticCrosshairMenuItems, g_menuSub); ++i) {
	const int digit = MenuRowDigit(i);
	const StaticCrosshairMenuAction action = kStaticCrosshairMenuItems[i].action;
	MenuRowStyle rowColor = cText;
	switch (action) {
		case StaticCrosshairMenuAction::Toggle:
			swprintf_s(buf, 192, UiText(UiId::Text_aed6a59e, L"[1] 静态准星 %s"), onoff(g_xhairSettings.enabled));
			rowColor = col(g_xhairSettings.enabled);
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
			wcsncpy_s(buf, _countof(buf), UiText(UiId::Text_5e98c394, L"[2] 重置静态准星参数（仅当前样式）"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = cMuted;
			break;
		}
		if (StaticCrosshairAdjustable(action))
			rowColor = action == StaticCrosshairMenuAction::CycleColor
				? MenuPreviewLabel(buf, _countof(buf), digit, rowColor.ink)
				: MenuChoiceLabel(buf, _countof(buf), digit, cAdjust);
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 2;
		if (action == StaticCrosshairMenuAction::Toggle) {
			y = SurfWrapDesign(y, cHint, UiText(UiId::Text_f04d3d3e, L"    外置叠加层绘制，用来瞄准，可与其他模块同时开"), MenuHintGap());
			y = SurfWrapDesign(y, RGB(255, 80, 80),
				UiText(UiId::Text_fcaa5e5d, L"    全屏模式可能不会生效，建议采用无边框窗口游玩"), MenuHintGap());
		} else if (action == StaticCrosshairMenuAction::CycleSize) {
			y = SurfWrapDesign(y, cHint, UiText(UiId::Text_7b43ffd4, L"    会根据游戏分辨率自适应大小"), MenuHintGap());
		}
	}
footerNav();

}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void XhairRingMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
	OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageRingCrosshair) return;
	wchar_t buf[192]{};
swprintf_s(buf, 192, UiText(UiId::Text_d83f10f4, L"动态准星  v%s"), SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
const int lh = MenuDesignLineH();
for (int i = MenuRowBegin(kRingCrosshairMenuItems, g_menuSub); i < MenuRowEnd(kRingCrosshairMenuItems, g_menuSub); ++i) {
	const int digit = MenuRowDigit(i);
	MenuRowStyle rowColor = cText;
	switch (kRingCrosshairMenuItems[i].action) {
	case RingCrosshairMenuAction::Toggle:
		swprintf_s(buf, 192, UiText(UiId::Text_e04e43c1, L"[1] 动态准星 %s"), onoff(g_xhairSettings.ringEnabled));
		rowColor = col(g_xhairSettings.ringEnabled);
		break;
	case RingCrosshairMenuAction::CycleColor: {
		const int rc = (g_xhairSettings.ringColor >= 0 && g_xhairSettings.ringColor < kXhairColorCount) ? g_xhairSettings.ringColor : 1;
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
		swprintf_s(buf, 192, UiText(UiId::Text_6bcb8876, L"[6] 枪械散布调试 %s"), onoff(g_optGunDebugSpread));
		rowColor = col(g_optGunDebugSpread);
		break;
	case RingCrosshairMenuAction::CycleStyle:
		swprintf_s(buf, 192, UiText(UiId::XhairRingStyle, L"[7] 动态准星样式 【%s】"), kXhairRingStyleNames[g_xhairSettings.ringStyle]);
		break;
	case RingCrosshairMenuAction::AdjustScale:
		swprintf_s(buf, 192, UiText(UiId::XhairRingScale, L"[8] 样式尺寸 【%d%%】"), g_xhairSettings.ringScale);
		break;
	case RingCrosshairMenuAction::CycleMotion:
		swprintf_s(buf, 192, UiText(UiId::XhairRingMotion, L"[9] 动效 【%s】"), kXhairRingMotionNames[g_xhairSettings.ringMotion]);
		break;
	case RingCrosshairMenuAction::OpenCf:
		wcsncpy_s(buf, 192, UiText(UiId::CfXhairEnter, L"[2] CF 动态准星 【进入设置】"), _TRUNCATE);
		break;
	default:
		buf[0] = L'\0';
		rowColor = cMuted;
		break;
	}
	{
		const RingCrosshairMenuAction ringAction = kRingCrosshairMenuItems[i].action;
		if (RingCrosshairAdjustable(ringAction)) {
			rowColor = ringAction == RingCrosshairMenuAction::CycleColor
				? MenuPreviewLabel(buf, _countof(buf), digit, rowColor.ink)
				: MenuChoiceLabel(buf, _countof(buf), digit, cAdjust);
		}
	}
	MenuRenumberItem(buf, _countof(buf), digit);
	line(y, rowColor, buf);
	y += lh + 4;
	switch (kRingCrosshairMenuItems[i].action) {
	case RingCrosshairMenuAction::CycleStyle:
		y = SurfWrapDesign(y - 4, cHint, UiText(UiId::XhairRingStyleHint, L"    支持第一人称和肩后视角。单独开启的第三人称准星优先，缺少散布数据时沿用原版圆环"), MenuHintGap());
		break;
	case RingCrosshairMenuAction::CycleMotion: {
		const wchar_t* hint = g_xhairSettings.ringStyle != 0 && g_xhairSettings.ringMotion >= 3
			? UiText(UiId::XhairRingReactiveHint, L"    散布扩大时触发动效，内侧标记始终跟随当前散布")
			: UiText(UiId::XhairRingMotionHint, L"    尺寸和动效仅影响自定义图形，散布范围不变");
		y = SurfWrapDesign(y - 4, cHint, hint, MenuHintGap());
		break;
	}
	case RingCrosshairMenuAction::ToggleGunDebugSpread:
		y = SurfWrapDesign(y - 4, cHint, UiText(UiId::Text_813fbba1, L"    开枪后在控制台观察 spread / avg / max 输出"), MenuHintGap());
		y = SurfWrapDesign(y, cHint, UiText(UiId::Text_4dc365f8, L"    用于临时测试枪械实际散布，关闭后恢复原值"), MenuHintGap());
		break;
	default:
		break;
	}
}
footerNav();

}

inline const wchar_t* XhairTextureGroupName(TexXhairGroup group) {
	switch (group) {
	case TexXhairGroup::Presets: return UiText(UiId::XhairTexPresets, L"原有预设");
	case TexXhairGroup::Bo6: return L"BO6";
	case TexXhairGroup::Bo7: return L"BO7";
	case TexXhairGroup::Custom: return UiText(UiId::XhairTexCustom, L"工坊及自定义");
	}
	return UiText(UiId::NoSelection, L"未选择");
}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void XhairTextureMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
	OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageTextureCrosshair) return;
	wchar_t buf[192]{};
	swprintf_s(buf, _countof(buf), UiText(UiId::Text_0ab934ba, L"贴图准星  v%s"), SKEETO_VERSION_W);
	line(10, cTitle, buf);
	rule();
	const auto current = TexXhairCurrentSelection();
	const auto* none = UiText(UiId::NoSelection, L"未选择");
	int y = SurfWrapDesign(48, cHint, UiText(UiId::Text_266fd4b0,
		L"    开启后切换分类或样式即可预览。每款准星单独记住大小和铺满设置。"), MenuHintGap());
	const int lh = MenuDesignLineH();
	for (int i = MenuRowBegin(kTextureCrosshairMenuItems, g_menuSub); i < MenuRowEnd(kTextureCrosshairMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		const auto& item = kTextureCrosshairMenuItems[i];
		const auto* format = UiText(item.id, item.text);
		MenuRowStyle rowColor = cText;
		switch (item.action) {
		case TextureCrosshairMenuAction::Toggle:
			swprintf_s(buf, _countof(buf), format, onoff(g_xhairSettings.textureEnabled));
			rowColor = col(g_xhairSettings.textureEnabled);
			break;
		case TextureCrosshairMenuAction::CycleGroup:
			swprintf_s(buf, _countof(buf), format, current.name || current.count ? XhairTextureGroupName(current.group) : none);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, cAdjust);
			break;
		case TextureCrosshairMenuAction::CycleMaterial: {
			wchar_t name[80]{}, style[96]{};
			if (current.name)
				MultiByteToWideChar(CP_UTF8, 0, current.name, -1, name, _countof(name));
			if (current.index >= 0)
				swprintf_s(style, _countof(style), L"%d/%d  %s", current.index + 1, current.count, name);
			swprintf_s(buf, _countof(buf), format, style[0] ? style : name[0] ? name : none);
			rowColor = MenuChoiceLabel(buf, _countof(buf), digit, cAdjust);
			break;
		}
		case TextureCrosshairMenuAction::CycleSize:
			if (g_xhairSettings.textureFullscreen) {
				wcsncpy_s(buf, UiText(UiId::Text_f80f9008, L"[4] 大小 【全屏时无效】"), _TRUNCATE);
				rowColor = cMuted;
			} else {
				swprintf_s(buf, _countof(buf), format, g_xhairSettings.textureSize);
				rowColor = MenuChoiceLabel(buf, _countof(buf), digit, cAdjust);
			}
			break;
		case TextureCrosshairMenuAction::ToggleFullScreen:
			swprintf_s(buf, _countof(buf), format, onoff(g_xhairSettings.textureFullscreen));
			rowColor = g_xhairSettings.textureEnabled ? col(g_xhairSettings.textureFullscreen) : cMuted;
			break;
		default:
			continue;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += lh + 4;
	}
	SurfWrapDesign(y, cMuted, UiText(UiId::Text_eda9d43f,
		L"    自定义 VMT/VTF 放入 materials/skeeto/xhair/，支持松散文件或 VPK。其他准星可与贴图叠加。"), MenuHintGap());
	footerNav();
}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void XhairTpMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
	OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageXhairThirdPerson) return;
	wchar_t buf[192]{};
swprintf_s(buf, 192, UiText(UiId::TextXhairTpPage, L"第三人称准星  v%s"), SKEETO_VERSION_W);
line(10, cTitle, buf);
rule();
int y = 48;
y = SurfWrapDesign(y, cHint, UiText(UiId::TextXhairTpPageHint, L"    第三人称改用射线定位的静态瞄点，第一人称保留原有准星设置"), MenuHintGap());
for (int i = MenuRowBegin(kXhairTpMenuItems, g_menuSub); i < MenuRowEnd(kXhairTpMenuItems, g_menuSub); ++i) {
	const int digit = MenuRowDigit(i);
	const XhairTpMenuItem& item = kXhairTpMenuItems[i];
	MenuRowStyle color = cMuted;
	buf[0] = 0;
	switch (item.action) {
	case XhairTpMenuAction::Toggle:
		swprintf_s(buf, 192, UiText(item.id, item.text), onoff(g_xhairSettings.thirdPersonEnabled));
		color = col(g_xhairSettings.thirdPersonEnabled);
		break;
	case XhairTpMenuAction::CycleStyle:
		swprintf_s(buf, 192, UiText(item.id, item.text), XhairTpStyleName());
		color = cText;
		break;
	case XhairTpMenuAction::CycleColor: {
		const int tc = (g_xhairSettings.thirdPersonColor >= 0 && g_xhairSettings.thirdPersonColor < kXhairColorCount) ? g_xhairSettings.thirdPersonColor : 2;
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
			: MenuChoiceLabel(buf, _countof(buf), digit, cAdjust);
	}
	MenuRenumberItem(buf, _countof(buf), MenuRowDigit(i));
	line(y, color, buf);
	y += MenuDesignLineH();
}
y = SurfWrapDesign(y, cHint, UiText(UiId::TextXhairTpStyleHint, L"    样式与比例参照静态准星：十字 / 十字+点 / 点 / 四角"), MenuHintGap());
footerNav();

}
