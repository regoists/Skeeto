#include "menu/pages/skeeto_help_debug_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/ui_ids/menu.generated.h"
#include "menu/pages/skeeto_support.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "bus/skeeto_hub_menu_externs.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "settings/skeeto_settings_save_schedule.h"
#include "ui_main/skeeto_mainui_layout_types.h"
#include "ui_main/skeeto_mainui_services.h"
#include <algorithm>

bool HelpDebugMenuKey(int digit) {
	if (g_menuPage != kMenuPageHelpDebug) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageRoot);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kHelpDebugMenuItems, g_menuSub, digit);
	if (!item) return true;
	switch (item->action) {
	case HelpDebugMenuAction::ToggleDebugLog:
		if (g_debugLogLaunch) {
			EngClientCmd("play buttons/button10");
			return true;
		}
		g_optDebugLog = g_optDebugLog == 0 ? 2 : g_optDebugLog == 2 ? 1 : 0;
		RequestLogMode(g_optDebugLog);
		SaveSettings();
		EngClientCmd("play buttons/button14");
		return true;
	case HelpDebugMenuAction::OpenDisclaimer:
		MenuNavigate(kMenuPageDisclaimer);
		EngClientCmd("play buttons/button14");
		return true;
	case HelpDebugMenuAction::OpenDeveloperUrl:
		MainUiServicesOpen(0, kSkeetoDeveloperUrl);
		return true;
	case HelpDebugMenuAction::OpenOpenSourceUrl:
		MainUiServicesOpen(0, kSkeetoOpenSourceUrl);
		return true;
	case HelpDebugMenuAction::OpenLogFolder:
		if (!MainUiServicesOpenLogFolder()) EngClientCmd("play buttons/button10");
		return true;
	case HelpDebugMenuAction::OpenSponsor:
		MenuNavigate(item->targetPage);
		EngClientCmd("play buttons/button14");
		return true;
	default:
		return true;
	}
}

bool DisclaimerMenuKey(int digit) {
	if (g_menuPage != kMenuPageDisclaimer) return false;

	if (digit == 0) {
		MenuNavigate(kMenuPageHelpDebug);
		EngClientCmd("play buttons/button11");
	}
	return true;
}

bool SponsorMenuKey(int digit) {
	if (g_menuPage != kMenuPageSponsor) return false;
	if (!digit) {
		MenuNavigate(kMenuPageHelpDebug);
		EngClientCmd("play buttons/button11");
	}
	return true;
}

void SponsorMenuPaint() {
	// The postcard and its controls are centred independently of the user's menu position.
	const int cw = g_menuClientCw, ch = g_menuClientCh;
	const auto [x, y, w, h] = sksupport::Layout(cw, ch);
	if (w <= 0) return;
	sksupport::Paint(x, y, w, h);

	const auto nav = UiText(UiId::Text_7ddb0a2b, L"[0] 返回    [/Esc 关闭");
	const int tw = SurfTextW(nav), tx = (cw - tw) / 2;
	const int pad = (std::max)(3, g_surfDefaultText.tall / 3);
	const int ty = y + h + 2 * pad;
	SurfColor(13, 19, 30, 211);
	SurfFill(tx - 2 * pad, ty - pad, tx + tw + 2 * pad, ty + g_surfDefaultText.tall + pad);
	SurfText(tx, ty, RGB(255, 241, 223), nav);
}
