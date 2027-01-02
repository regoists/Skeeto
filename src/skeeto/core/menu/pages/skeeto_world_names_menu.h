#pragma once
#include "settings/skeeto_glow_settings.h"
#include "hud/satellite/skeeto_hud.h"
#include "menu/shell/skeeto_menu_page.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "hud/team/skeeto_survivor_glow_palette.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/team.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "menu/shell/skeeto_menu_pages.h"
#endif
#include <Windows.h>

#include "hud/team/skeeto_team_world_hud.h"

enum class WorldNamesMenuAction : unsigned char { ToggleVisible, CycleColor, AdjustSize, ResetStyle };
struct WorldNamesMenuItem { WorldNamesMenuAction action; };
inline constexpr WorldNamesMenuItem kWorldNamesMenuItems[] = {
	{WorldNamesMenuAction::ToggleVisible}, {WorldNamesMenuAction::CycleColor},
	{WorldNamesMenuAction::AdjustSize}, {WorldNamesMenuAction::ResetStyle},
};

template <class Line, class Rule, class Footer, class OnOff, class Col>
void WorldNamesMenuPaint(Line line, Rule rule, Footer footerNav,
	COLORREF cTitle, COLORREF cText, COLORREF cMuted, COLORREF cAdjust, OnOff onoff, Col col) {
	if (g_menuPage != kMenuPageWorldNamesColor) return;
	wchar_t buf[192]{};
	line(10, cTitle, UiText(UiId::WorldNamesSettings, L"人物ID样式"));
	rule();
	int y = 80;
	const int rowStep = MenuDesignLineH() + MenuHintGap();
	for (int i = MenuRowBegin(kWorldNamesMenuItems, g_menuSub); i < MenuRowEnd(kWorldNamesMenuItems, g_menuSub); ++i) {
		const int digit = MenuRowDigit(i);
		MenuRowStyle rowColor = cText;
		switch (kWorldNamesMenuItems[i].action) {
		case WorldNamesMenuAction::ToggleVisible:
			swprintf_s(buf, 192, L"[1] %s %s", UiText(UiId::TeamWorldNames, L"无条件显示人物ID"), onoff(g_optTeamWorldNames));
			rowColor = col(g_optTeamWorldNames);
			break;
		case WorldNamesMenuAction::CycleColor: {
			const wchar_t* colorName = UiText(UiId::WorldNamesCustomColor, L"自定义");
			if (g_teamWorldNamesColor == RGB(210, 235, 255)) colorName = UiText(UiId::WorldNamesDefaultColor, L"默认淡蓝白");
			else for (int color = 0; color < kSurvivorGlowPaletteCount; ++color)
				if (g_teamWorldNamesColor == kSurvivorGlowPalette[color]) { colorName = kSurvivorGlowPaletteNames[color]; break; }
			swprintf_s(buf, 192, UiText(UiId::WorldNamesCycleRow, L"[2] 文字颜色 【%s】"), colorName);
			rowColor = MenuPreviewLabel(buf, _countof(buf), digit, (COLORREF)g_teamWorldNamesColor);
			break;
		}
		case WorldNamesMenuAction::AdjustSize:
			swprintf_s(buf, 192, UiText(UiId::WorldNamesSizeRow, L"[%d] 文字大小 【%d】  - / + 调节"), 3, g_teamWorldNamesSize);
			rowColor = MenuShortcutLabel(buf, _countof(buf), MenuRowDigit(i), cAdjust);
			break;
		case WorldNamesMenuAction::ResetStyle:
			wcsncpy_s(buf, _countof(buf), UiText(UiId::WorldNamesStyleReset, L"[4] 恢复默认颜色与大小"), _TRUNCATE);
			break;
		default:
			buf[0] = L'\0';
			rowColor = cMuted;
			break;
		}
		MenuRenumberItem(buf, _countof(buf), digit);
		line(y, rowColor, buf);
		y += rowStep;
	}
	SurfWrapDesign(y, cMuted, UiText(UiId::WorldNamesCommandHint,
		L"精确调色：skeeto_world_names_color R G B；字号：skeeto_world_names_size 12..22"), MenuHintGap());
	footerNav();
}

bool WorldNamesMenuKey(int digit);
bool WorldNamesMenuAdjust(int dir);
