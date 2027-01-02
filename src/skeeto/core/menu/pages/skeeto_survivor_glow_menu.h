#pragma once
#include "shared/skeeto_client_perf_types.h"
#include "menu/pages/skeeto_custom_hud_hub_menu.h"
#include "settings/skeeto_glow_settings.h"
#include "menu/shell/skeeto_menu_page.h"
#include "clientux/system/skeeto_no_corpse_externs.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/pages/skeeto_survivor_glow_menu_externs.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/team.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include <Windows.h>

enum class SurvivorGlowMenuAction : unsigned char {
	SelectSurvivor,
	ToggleAlways,
	SelectBrightness,
	SelectBlur,
	ResetRenderValues,
	SelectStateColor,
	ResetStateColors,
};
struct SurvivorGlowMenuItem {
	UiToken labelId;
	const wchar_t* label;
	SurvivorGlowMenuAction action;
	int valueIndex;
};
inline constexpr SurvivorGlowMenuItem kSurvivorGlowMenuItems[] = {
	{UiId::Text_13a3f87f, L"Nick 尼克", SurvivorGlowMenuAction::SelectSurvivor, 0},
	{UiId::Text_fb8ee8a6, L"Rochelle 罗谢尔", SurvivorGlowMenuAction::SelectSurvivor, 1},
	{UiId::Text_2db167d6, L"Coach 教练", SurvivorGlowMenuAction::SelectSurvivor, 2},
	{UiId::Text_979c5712, L"Ellis 艾利斯", SurvivorGlowMenuAction::SelectSurvivor, 3},
	{UiId::Text_5ee06449, L"Bill 比尔", SurvivorGlowMenuAction::SelectSurvivor, 4},
	{UiId::Text_efe5ac5b, L"Zoey 佐伊", SurvivorGlowMenuAction::SelectSurvivor, 5},
	{UiId::Text_960267f2, L"Francis 弗朗西斯", SurvivorGlowMenuAction::SelectSurvivor, 6},
	{UiId::Text_1c33624d, L"Louis 路易斯", SurvivorGlowMenuAction::SelectSurvivor, 7},
	{UiId::Text_a44ae3aa, L"[9] 常驻显示队友描边 %s", SurvivorGlowMenuAction::ToggleAlways, -1},
	{UiId::Text_0dbfc110, L"[1] %s描边亮度 【%d%%】", SurvivorGlowMenuAction::SelectBrightness, 0},
	{UiId::Text_097ea996, L"[2] %s描边柔化范围 【%d%%】", SurvivorGlowMenuAction::SelectBlur, 1},
	{UiId::Text_9ff5f540, L"[3] 两项恢复 100% 原值", SurvivorGlowMenuAction::ResetRenderValues, -1},
	{UiId::Text_7a6f89c0, L"被胆汁影响的感染者", SurvivorGlowMenuAction::SelectStateColor, 0},
	{UiId::Text_4adf48f8, L"近处物品", SurvivorGlowMenuAction::SelectStateColor, 1},
	{UiId::Text_192eeff5, L"被胆汁影响的生还者", SurvivorGlowMenuAction::SelectStateColor, 2},
	{UiId::Text_814b05ff, L"远处物品", SurvivorGlowMenuAction::SelectStateColor, 3},
	{UiId::Text_0548bbb1, L"危急生命状态生还者", SurvivorGlowMenuAction::SelectStateColor, 4},
	{UiId::Text_524074ac, L"[9] 五项颜色全部恢复启用前原值", SurvivorGlowMenuAction::ResetStateColors, -1},
};
inline constexpr int SurvivorGlowMenuItemCount() {
	return static_cast<int>(sizeof(kSurvivorGlowMenuItems) / sizeof(kSurvivorGlowMenuItems[0]));
}
inline constexpr int SurvivorGlowMenuPageCount() {
	return (SurvivorGlowMenuItemCount() + kMenuItemsPerPage - 1) / kMenuItemsPerPage;
}
inline constexpr bool SurvivorGlowMenuItemsValid() {
	if (SurvivorGlowMenuItemCount() != 18 || SurvivorGlowMenuPageCount() != 2) return false;
	int survivors = 0, states = 0, brightness = 0, blur = 0;
	for (int i = 0; i < SurvivorGlowMenuItemCount(); ++i) {
		const SurvivorGlowMenuItem& item = kSurvivorGlowMenuItems[i];
		if (item.action == SurvivorGlowMenuAction::SelectSurvivor) {
			if (item.valueIndex < 0 || item.valueIndex >= 8) return false;
			++survivors;
		} else if (item.action == SurvivorGlowMenuAction::SelectStateColor) {
			if (item.valueIndex < 0 || item.valueIndex >= kGlowStateCvarCount) return false;
			++states;
		} else if (item.action == SurvivorGlowMenuAction::SelectBrightness) {
			if (item.valueIndex != 0) return false;
			++brightness;
		} else if (item.action == SurvivorGlowMenuAction::SelectBlur) {
			if (item.valueIndex != 1) return false;
			++blur;
		}
	}
	return survivors == 8 && states == kGlowStateCvarCount && brightness == 1 && blur == 1;
}
static_assert(SurvivorGlowMenuItemsValid(), "survivor glow menu order or pagination needs review");
inline const SurvivorGlowMenuItem* SurvivorGlowMenuItemAt(int subpage, int digit) {
	return MenuRowAt(kSurvivorGlowMenuItems, subpage, digit);
}
inline bool SurvivorGlowMenuCharacterPage(int subpage) {
	const SurvivorGlowMenuItem* first = SurvivorGlowMenuItemAt(subpage, 1);
	return first && first->action == SurvivorGlowMenuAction::SelectSurvivor;
}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void SurvivorGlowMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageSurvivorGlow) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_825c906a, L"描边设置 (%d/2)"), g_menuSub + 1);
	line(10, cTitle, buf);
	rule();
	int y = 82;
	const bool characters = SurvivorGlowMenuCharacterPage(g_menuSub);
	line(48, cAdjust, characters
		? UiText(UiId::Text_b2d70d11, L"按数字选择角色，再用 - / + 实时切换；服务器默认表示完全不覆盖。")
		: UiText(UiId::Text_a101ed16, L"按数字选择项目，再用 - / + 调节；原值表示完全不接管该项。"));
	for (int i = MenuRowBegin(kSurvivorGlowMenuItems, g_menuSub); i < MenuRowEnd(kSurvivorGlowMenuItems, g_menuSub); ++i) {
		const SurvivorGlowMenuItem& item = kSurvivorGlowMenuItems[i];
		const int digit = MenuRowDigit(i);
		const wchar_t* label = UiText(item.labelId, item.label);
		MenuRowStyle row = cText;
		switch (item.action) {
		case SurvivorGlowMenuAction::SelectSurvivor: {
			wchar_t value[80]{};
			SurvivorGlowDescribeW(item.valueIndex, value, 80);
			swprintf_s(buf, 192, L"[%d] %s%s 【%s】", digit,
				item.valueIndex == g_survivorGlowSel ? L"> " : L"", label, value);
			const int color = g_survivorGlowColor[item.valueIndex];
			row = color >= 0 ? RGB(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF) : cMuted;
			break;
		}
		case SurvivorGlowMenuAction::ToggleAlways:
			y += 2;
			swprintf_s(buf, 192, label, onoff(g_optSurvivorGlowAlways));
			row = col(g_optSurvivorGlowAlways);
			break;
		case SurvivorGlowMenuAction::SelectBrightness:
			swprintf_s(buf, 192, label, g_survivorGlowRenderSel == item.valueIndex ? L"> " : L"", g_survivorGlowBrightnessPct);
			break;
		case SurvivorGlowMenuAction::SelectBlur:
			swprintf_s(buf, 192, label, g_survivorGlowRenderSel == item.valueIndex ? L"> " : L"", g_survivorGlowBlurPct);
			break;
		case SurvivorGlowMenuAction::SelectStateColor: {
			wchar_t value[72]{};
			GlowStateDescribeW(item.valueIndex, value, 72);
			swprintf_s(buf, 192, L"[%d] %s%s 【%s】", digit,
				g_survivorGlowRenderSel == item.valueIndex + 2 ? L"> " : L"", label, value);
			const int color = g_glowStateColor[item.valueIndex];
			row = color >= 0 ? RGB(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF) : cMuted;
			break;
		}
		case SurvivorGlowMenuAction::ResetRenderValues:
		case SurvivorGlowMenuAction::ResetStateColors:
			wcsncpy_s(buf, _countof(buf), label, _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		if (item.action == SurvivorGlowMenuAction::ResetStateColors) {
			line(y + 2, row, buf);
			y += MenuDesignLineH() + 8;
			continue;
		}
		line(y, row, buf);
		y += MenuDesignLineH() + MenuHintGap();
	}
	if (characters) {
		y = SurfWrapDesign(y, cMuted,
			UiText(UiId::Text_4fa0bd38, L"复用原版描边，只固定队友描边透明度；不创建模型轮廓、不写实体。"), MenuHintGap());
		y = SurfWrapDesign(y, RGB(255, 205, 55),
			UiText(UiId::Text_0cc27bc1, L"考虑游戏平衡，写实模式下会限制此功能。"), MenuHintGap());
		y = SurfWrapDesign(y, cMuted,
			UiText(UiId::Text_74feaabf, L"控制台精确调色示例：skeeto_glow_bill 111 175 69；输入 default 恢复服务器默认。"),
			MenuHintGap());
	} else {
		y = SurfWrapDesign(y, cMuted,
			UiText(UiId::Text_2c679ba6, L"直接使用原版颜色 CVar；不改描边距离、透视规则或实体状态。"), MenuHintGap());
		y = SurfWrapDesign(y, cMuted,
			UiText(UiId::Text_27c0c340, L"各项独立于常态角色描边；关闭接管后立即恢复启用前的数值。"), MenuHintGap());
	}
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	if (!g_menuLayoutDry) {
		const int pageCount = SurvivorGlowMenuPageCount();
		const wchar_t* tip = g_menuSub <= 0 ? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）")
			: g_menuSub >= pageCount - 1 ? UiText(UiId::Text_465c2dbc, L"← 上一页（←键）")
			: UiText(UiId::Text_240b755c, L"←/→ 翻页（方向键）");
		static unsigned long s_glowPageTipFont = 0;
		static int s_glowPageTipFontEpoch = 0;
		const unsigned long useFont = MenuOutlineTipFont(&s_glowPageTipFont, &s_glowPageTipFontEpoch);
		const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
		SurfTextAt(useFont, MenuSx(14), tipY, RGB(255, 56, 56), tip);
	}
	footerNav();
}

bool SurvivorGlowMenuKey(int digit);
bool SurvivorGlowMenuAdjust(int dir);