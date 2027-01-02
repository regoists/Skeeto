#pragma once
#include "menu/shell/skeeto_menu_page.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/crosshair.generated.h"
#include "view/skeeto_xhair_style.h"
#include "view/skeeto_xhair_texture.h"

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

struct MenuPagePaint;
void XhairHubMenuPaint(MenuPagePaint& ui);
void XhairStaticMenuPaint(MenuPagePaint& ui);
void XhairRingMenuPaint(MenuPagePaint& ui);

inline const wchar_t* XhairTextureGroupName(TexXhairGroup group) {
	switch (group) {
	case TexXhairGroup::Presets: return UiText(UiId::XhairTexPresets, L"原有预设");
	case TexXhairGroup::Bo6: return L"BO6";
	case TexXhairGroup::Bo7: return L"BO7";
	case TexXhairGroup::Custom: return UiText(UiId::XhairTexCustom, L"工坊及自定义");
	}
	return UiText(UiId::NoSelection, L"未选择");
}

void XhairTextureMenuPaint(MenuPagePaint& ui);
void XhairTpMenuPaint(MenuPagePaint& ui);
