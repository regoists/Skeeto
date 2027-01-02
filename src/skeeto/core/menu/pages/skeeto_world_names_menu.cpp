#include "menu/pages/skeeto_world_names_menu.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/team.generated.h"
#include "shared/ui_ids/common.generated.h"
#include "hud/team/skeeto_survivor_glow_palette.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "hud/team/skeeto_team_world_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"

// Slot zero starts a new cycle for both the default and any custom color.
static int WorldNamesPaletteIndex(int color) {
	for (int i = 0; i < kSurvivorGlowPaletteCount; ++i)
		if (color == kSurvivorGlowPalette[i]) return i + 1;
	return 0;
}

bool WorldNamesMenuKey(int digit) {
	if (g_menuPage != kMenuPageWorldNamesColor) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageWorldHud);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const WorldNamesMenuItem* item = MenuRowAt(kWorldNamesMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case WorldNamesMenuAction::ToggleVisible:
		TeamWorldNamesToggle();
		break;
	case WorldNamesMenuAction::CycleColor:
	case WorldNamesMenuAction::AdjustSize:
		return MenuSelectChoice(digit);
	case WorldNamesMenuAction::ResetStyle:
		TeamWorldNamesApplyStyle({});
		break;
	default:
		return true;
	}
	EngClientCmd("play buttons/button14");
	return true;
}

bool WorldNamesMenuAdjust(int dir) {
	if (g_menuPage != kMenuPageWorldNamesColor) return false;
	const auto* selected = MenuRowAt(kWorldNamesMenuItems, g_menuSub, MenuChoiceDigit());
	TeamWorldNameStyle style = g_teamWorldNames.style;
	if (selected && selected->action == WorldNamesMenuAction::CycleColor) {
		const int next = MenuCycleWrap(WorldNamesPaletteIndex(style.color), 0, kSurvivorGlowPaletteCount, dir);
		style.color = next ? kSurvivorGlowPalette[next - 1] : TeamWorldNameStyle::kDefaultColor;
	} else {
		style.size = ClampAdd(style.size, dir < 0 ? -2 : 2, TeamWorldNameStyle::kMinSize, TeamWorldNameStyle::kMaxSize);
	}
	TeamWorldNamesApplyStyle(style);
	return true;
}

void WorldNamesMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageWorldNamesColor) return;
	wchar_t buf[192]{};
	ui.Line(10, ui.cTitle, UiText(UiId::WorldNamesSettings, L"人物ID样式"));
	ui.Rule();
	int y = 80;
	const int rowStep = MenuDesignLineH() + MenuHintGap();
	for (int i = MenuRowBegin(kWorldNamesMenuItems, g_menuSub); i < MenuRowEnd(kWorldNamesMenuItems, g_menuSub);
	    ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = ui.cText;
		switch (kWorldNamesMenuItems[i].action) {
		case WorldNamesMenuAction::ToggleVisible:
			swprintf_s(buf, 192, L"[1] %s %s", UiText(UiId::TeamWorldNames, L"无条件显示人物ID"),
			    MenuOnOff(g_teamWorldNames.enabled));
			rowColor = MenuToggleStyle(g_teamWorldNames.enabled);
			break;
		case WorldNamesMenuAction::CycleColor: {
			const wchar_t* colorName = UiText(UiId::WorldNamesCustomColor, L"自定义");
			if (g_teamWorldNames.style.color == TeamWorldNameStyle::kDefaultColor)
				colorName = UiText(UiId::WorldNamesDefaultColor, L"默认淡蓝白");
			else if (const int index = WorldNamesPaletteIndex(g_teamWorldNames.style.color))
				colorName = kSurvivorGlowPaletteNames[index - 1];
			swprintf_s(buf, 192, UiText(UiId::WorldNamesCycleRow, L"[2] 文字颜色 【%s】"), colorName);
			rowColor = MenuPreviewLabel(buf, _countof(buf), digit, (COLORREF)g_teamWorldNames.style.color);
			break;
		}
		case WorldNamesMenuAction::AdjustSize:
			swprintf_s(buf, 192, UiText(UiId::WorldNamesSizeRow, L"[%d] 文字大小 【%d】  - / + 调节"), 3,
			    g_teamWorldNames.style.size);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), ui.cAdjust);
			break;
		case WorldNamesMenuAction::ResetStyle:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::WorldNamesStyleReset, L"[4] 恢复默认颜色与大小"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = ui.cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, rowColor, buf);
		y += rowStep;
	}
	SurfWrapDesign(y, ui.cMuted,
	    UiText(UiId::WorldNamesCommandHint,
	        L"精确调色：skeeto_world_names_color R G B；字号：skeeto_world_names_size 12..22"),
	    MenuHintGap());
	ui.Footer();
}
