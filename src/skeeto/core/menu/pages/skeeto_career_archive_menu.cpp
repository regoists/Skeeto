#include "menu/pages/skeeto_career_archive_menu.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "menu/shell/skeeto_menu_navigate.h"

bool CareerArchiveMenuKey(int digit) {
	if (g_menuPage != kMenuPageCareerArchive) return false;
	if (digit == 0) { MenuNavigate(kMenuPageRoot); EngClientCmd("play buttons/button11"); return true; }
	const CareerArchiveMenuItem* item = MenuRowAt(kCareerArchiveMenuItems, 0, digit);
	if (!item) return false;
	switch (item->action) {
	case CareerArchiveMenuAction::Refresh:
		CareerArchiveRefresh();
		break;
	}
	EngClientCmd("play buttons/button14");
	return true;
}
