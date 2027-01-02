#include "menu/pages/skeeto_world_names_menu.h"
#include "hud/team/skeeto_team_world_hud.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "shared/skeeto_bounded_step.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

static void TeamWorldNamesAdjustSize(int delta) {
	g_teamWorldNamesSize = ClampAdd(g_teamWorldNamesSize, delta < 0 ? -2 : 2, 12, 22);
	SaveSettings();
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
		g_optTeamWorldNames = !g_optTeamWorldNames;
		SaveSettings();
		break;
	case WorldNamesMenuAction::CycleColor:
	case WorldNamesMenuAction::AdjustSize:
		return MenuSelectChoice(digit);
	case WorldNamesMenuAction::ResetStyle:
		g_teamWorldNamesColor = RGB(210, 235, 255);
		g_teamWorldNamesSize = 14;
		SaveSettings();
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
	if (selected && selected->action == WorldNamesMenuAction::CycleColor) {
		int current = 0;
		for (int i = 0; i < kSurvivorGlowPaletteCount; ++i)
			if (g_teamWorldNamesColor == kSurvivorGlowPalette[i]) { current = i + 1; break; }
		const int next = MenuCycleWrap(current, 0, kSurvivorGlowPaletteCount, dir);
		g_teamWorldNamesColor = next ? kSurvivorGlowPalette[next - 1] : RGB(210, 235, 255);
		SaveSettings();
	} else TeamWorldNamesAdjustSize(dir);
	return true;
}
