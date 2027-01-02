#include "menu/pages/skeeto_platform_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"

bool PlatformMenuKey(int digit) {
	if (g_menuPage == kMenuPageBackItems) {
		if (digit == 0) {
			MenuNavigate(kMenuPageSkeetoScript);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const ClientBackItemMenuItem* item = MenuRowAt(kClientBackItemMenuItems, g_menuSub, digit);
		if (!item) return true;
		bool& setting = ClientUxBackItemSetting(item->setting);
		setting = !setting;
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	if (g_menuPage == kMenuPageNecolaStartup) {
		if (digit == 0) {
			MenuNavigate(kMenuPageRoot, 1);
			EngClientCmd("play buttons/button11");
			return true;
		}
		const NecolaStartupMenuItem* item = MenuRowAt(kNecolaStartupMenuItems, g_menuSub, digit);
		if (!item) return true;
		switch (item->action) {
		case NecolaStartupMenuAction::ToggleAutoload:
			g_optNecolaAutoload = !g_optNecolaAutoload;
			break;
		default:
			return true;
		}
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	}
	return false;
}