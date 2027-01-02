#include "menu/pages/skeeto_survivor_glow_menu.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/common.generated.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "settings/skeeto_listen_local_settings.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "settings/skeeto_glow_settings.h"
#include "menu/pages/skeeto_custom_hud_hub_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_runtime.h"
#include "shared/ui_ids/team.generated.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "hud/team/skeeto_survivor_glow_palette.h"
#include "hud/team/skeeto_survivor_glow.h"

static int GlowStateMenuIndex(int kind) {
	if (kind < 0 || kind >= kGlowStateCvarCount) return 0;
	const int color = g_glowStateColor[kind];
	if (color < 0) return 0;
	for (int i = 0; i < kSurvivorGlowPaletteCount; ++i)
		if (color == kSurvivorGlowPalette[i]) return i + 1;
	return -1;
}

void GlowStateDescribeW(int kind, wchar_t* out, size_t cap) {
	if (!out || cap == 0) return;
	out[0] = 0;
	if (kind < 0 || kind >= kGlowStateCvarCount) return;
	const int color = g_glowStateColor[kind];
	const int idx = GlowStateMenuIndex(kind);
	if (idx == 0) {
		wcsncpy(out, UiText(UiId::Text_a90d2811, L"启用前原值"), cap - 1);
		out[cap - 1] = 0;
		return;
	}
	const int r = color & 0xFF, g = (color >> 8) & 0xFF, b = (color >> 16) & 0xFF;
	if (idx > 0)
		swprintf_s(out, cap, L"%s #%02X%02X%02X", kSurvivorGlowPaletteNames[idx - 1], r, g, b);
	else
		swprintf_s(out, cap, UiText(UiId::Text_8d6db2d8, L"自定义 #%02X%02X%02X"), r, g, b);
}

static void GlowStateCycleSelected(int delta) {
	// Only SelectStateColor rows can set a render selection above blur.
	const int kind = g_survivorGlowRenderSel - 2;
	const int count = kSurvivorGlowPaletteCount + 1;
	int idx = GlowStateMenuIndex(kind);
	if (idx < 0) idx = 1;
	idx = (idx + (delta < 0 ? -1 : 1) + count) % count;
	g_glowStateColor[kind] = idx == 0 ? -1 : kSurvivorGlowPalette[idx - 1];
	ClientUxApplyForceCvars(true);
	SaveSettings();
	EngClientCmd("play buttons/button14");
}

static int SurvivorGlowMenuIndex(int character) {
	if (character < 0 || character >= kTeamHudCharMax) return 0;
	const int color = g_survivorGlowColor[character];
	if (color < 0) return 0;
	if (color == kSurvivorGlowPreset[character]) return 1;
	for (int i = 0; i < kSurvivorGlowPaletteCount; ++i)
		if (color == kSurvivorGlowPalette[i]) return i + 2;
	return -1;
}

void SurvivorGlowDescribeW(int character, wchar_t* out, size_t cap) {
	if (!out || cap == 0) return;
	out[0] = 0;
	if (character < 0 || character >= kTeamHudCharMax) return;
	const int color = g_survivorGlowColor[character];
	const int idx = SurvivorGlowMenuIndex(character);
	if (idx == 0) {
		wcsncpy(out, UiText(UiId::Text_69c11909, L"服务器默认"), cap - 1);
		out[cap - 1] = 0;
		return;
	}
	const int r = color & 0xFF, g = (color >> 8) & 0xFF, b = (color >> 16) & 0xFF;
	if (idx == 1)
		swprintf_s(out, cap, UiText(UiId::Text_ee61609c, L"SKT预设 #%02X%02X%02X"), r, g, b);
	else if (idx >= 2)
		swprintf_s(out, cap, L"%s #%02X%02X%02X", kSurvivorGlowPaletteNames[idx - 2], r, g, b);
	else
		swprintf_s(out, cap, UiText(UiId::Text_8d6db2d8, L"自定义 #%02X%02X%02X"), r, g, b);
}

static void SurvivorGlowCycleSelected(int delta) {
	if (g_survivorGlowSel < 0 || g_survivorGlowSel >= kTeamHudCharMax) g_survivorGlowSel = 0;
	const int count = kSurvivorGlowPaletteCount + 2;
	int idx = SurvivorGlowMenuIndex(g_survivorGlowSel);
	if (idx < 0) idx = 1;
	idx = (idx + (delta < 0 ? -1 : 1) + count) % count;
	const int color = idx == 0 ? -1 : idx == 1 ? kSurvivorGlowPreset[g_survivorGlowSel] : kSurvivorGlowPalette[idx - 2];
	SurvivorGlowApplyColor(g_survivorGlowSel, color);
}

static void SurvivorGlowAdjustRender(int delta) {
	int* value = g_survivorGlowRenderSel == 1
		? &g_survivorGlowBlurPct : &g_survivorGlowBrightnessPct;
	*value = ClampAdd(*value, delta < 0 ? -10 : 10, 50, 200);
	ClientUxApplyForceCvars(true);
	SaveSettings();
	Log("survivor glow render: brightness=%d blur=%d selected=%d",
		g_survivorGlowBrightnessPct, g_survivorGlowBlurPct, g_survivorGlowRenderSel);
	EngClientCmd("play buttons/button14");
}

bool SurvivorGlowMenuKey(int digit) {
	if (g_menuPage != kMenuPageSurvivorGlow) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageCombatVisual);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const SurvivorGlowMenuItem* item = SurvivorGlowMenuItemAt(g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case SurvivorGlowMenuAction::SelectSurvivor:
		g_survivorGlowSel = item->valueIndex;
		EngClientCmd("play buttons/button14");
		break;
	case SurvivorGlowMenuAction::ToggleAlways:
		SurvivorGlowToggleAlways();
		EngClientCmd("play buttons/button14");
		break;
	case SurvivorGlowMenuAction::SelectBrightness:
	case SurvivorGlowMenuAction::SelectBlur:
		g_survivorGlowRenderSel = item->valueIndex;
		EngClientCmd("play buttons/button14");
		break;
	case SurvivorGlowMenuAction::ResetRenderValues:
		g_survivorGlowBrightnessPct = 100;
		g_survivorGlowBlurPct = 100;
		ClientUxApplyForceCvars(true);
		SaveSettings();
		EngClientCmd("play buttons/button14");
		break;
	case SurvivorGlowMenuAction::SelectStateColor:
		g_survivorGlowRenderSel = item->valueIndex + 2;
		EngClientCmd("play buttons/button14");
		break;
	case SurvivorGlowMenuAction::ResetStateColors:
		for (int i = 0; i < kGlowStateCvarCount; ++i) g_glowStateColor[i] = -1;
		ClientUxApplyForceCvars(true);
		SaveSettings();
		EngClientCmd("play buttons/button14");
		break;
	default:
		return true;
	}
	return true;
}

bool SurvivorGlowMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageSurvivorGlow) return false;
	if (SurvivorGlowMenuCharacterPage(g_menuSub)) SurvivorGlowCycleSelected(dir);
	else if (g_survivorGlowRenderSel <= 1) SurvivorGlowAdjustRender(dir);
	else GlowStateCycleSelected(dir);
	return true;
}

void SurvivorGlowMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageSurvivorGlow) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::Text_825c906a, L"描边设置 (%d/2)"), g_menuSub + 1);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 82;
	const bool characters = SurvivorGlowMenuCharacterPage(g_menuSub);
	ui.Line(48, ui.cAdjust,
	    characters ? UiText(UiId::Text_b2d70d11, L"按数字选择角色，再用 - / + 实时切换；服务器默认表示完全不覆盖。")
	               : UiText(UiId::Text_a101ed16, L"按数字选择项目，再用 - / + 调节；原值表示完全不接管该项。"));
	for (int i = MenuRowBegin(kSurvivorGlowMenuItems, g_menuSub); i < MenuRowEnd(kSurvivorGlowMenuItems, g_menuSub);
	    ++i) {
		const SurvivorGlowMenuItem& item = kSurvivorGlowMenuItems[i];
		const int digit = MenuRowDigit(i);
		const wchar_t* label = UiText(item.labelId, item.label);
		MenuRowStyle row = ui.cText;
		switch (item.action) {
		case SurvivorGlowMenuAction::SelectSurvivor: {
			wchar_t value[80]{};
			SurvivorGlowDescribeW(item.valueIndex, value, 80);
			swprintf_s(buf, 192, L"[%d] %s%s 【%s】", digit, item.valueIndex == g_survivorGlowSel ? L"> " : L"",
			    label, value);
			const int color = g_survivorGlowColor[item.valueIndex];
			row = color >= 0 ? RGB(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF) : ui.cMuted;
			break;
		}
		case SurvivorGlowMenuAction::ToggleAlways:
			y += 2;
			swprintf_s(buf, 192, label, MenuOnOff(g_optSurvivorGlowAlways));
			row = MenuToggleStyle(g_optSurvivorGlowAlways);
			break;
		case SurvivorGlowMenuAction::SelectBrightness:
			swprintf_s(buf, 192, label, g_survivorGlowRenderSel == item.valueIndex ? L"> " : L"",
			    g_survivorGlowBrightnessPct);
			break;
		case SurvivorGlowMenuAction::SelectBlur:
			swprintf_s(buf, 192, label, g_survivorGlowRenderSel == item.valueIndex ? L"> " : L"",
			    g_survivorGlowBlurPct);
			break;
		case SurvivorGlowMenuAction::SelectStateColor: {
			wchar_t value[72]{};
			GlowStateDescribeW(item.valueIndex, value, 72);
			swprintf_s(buf, 192, L"[%d] %s%s 【%s】", digit,
			    g_survivorGlowRenderSel == item.valueIndex + 2 ? L"> " : L"", label, value);
			const int color = g_glowStateColor[item.valueIndex];
			row = color >= 0 ? RGB(color & 0xFF, (color >> 8) & 0xFF, (color >> 16) & 0xFF) : ui.cMuted;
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
			ui.Line(y + 2, row, buf);
			y += MenuDesignLineH() + 8;
			continue;
		}
		ui.Line(y, row, buf);
		y += MenuDesignLineH() + MenuHintGap();
	}
	if (characters) {
		y = SurfWrapDesign(y, ui.cMuted,
		    UiText(UiId::Text_4fa0bd38, L"复用原版描边，只固定队友描边透明度；不创建模型轮廓、不写实体。"),
		    MenuHintGap());
		y = SurfWrapDesign(y, RGB(255, 205, 55),
		    UiText(UiId::Text_0cc27bc1, L"考虑游戏平衡，写实模式下会限制此功能。"), MenuHintGap());
		y = SurfWrapDesign(y, ui.cMuted,
		    UiText(UiId::Text_74feaabf,
		        L"控制台精确调色示例：skeeto_glow_bill 111 175 69；输入 default 恢复服务器默认。"),
		    MenuHintGap());
	} else {
		y = SurfWrapDesign(y, ui.cMuted,
		    UiText(UiId::Text_2c679ba6, L"直接使用原版颜色 CVar；不改描边距离、透视规则或实体状态。"),
		    MenuHintGap());
		y = SurfWrapDesign(y, ui.cMuted,
		    UiText(UiId::Text_27c0c340, L"各项独立于常态角色描边；关闭接管后立即恢复启用前的数值。"),
		    MenuHintGap());
	}
	MenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
	if (!g_menuLayoutDry) {
		const int pageCount = SurvivorGlowMenuPageCount();
		const wchar_t* tip = g_menuSub <= 0               ? UiText(UiId::Text_b825dd88, L"→ 下一页（→键）")
		                     : g_menuSub >= pageCount - 1 ? UiText(UiId::Text_465c2dbc, L"← 上一页（←键）")
		                                                  : UiText(UiId::Text_240b755c, L"←/→ 翻页（方向键）");
		const unsigned long useFont = MenuOutlineTipFont();
		const int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
		SurfTextAt(useFont, MenuSx(14), tipY, RGB(255, 56, 56), tip);
	}
	ui.Footer();
}
