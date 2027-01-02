#include "menu/pages/skeeto_client_perf_menu.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "settings/skeeto_perf_guard_settings.h"
#include "skeeto_version.generated.h"

bool ClientPerfMenuKey(int digit) {
	if (g_menuPage != kMenuPageClientPerf) return false;
	if (digit == 0) {
		MenuNavigate(kMenuPageSkeetoScript, 2);
		EngClientCmd("play buttons/button11");
		return true;
	}
	const auto* item = MenuRowAt(kClientPerfMenuItems, g_menuSub, digit);
	if (!item) return true;
	if (item->action == kClientPerfListenNet && !ListenDetectHost()) {
		EngClientCmd("play buttons/button10");
		return true;
	}
	ClientPerfToggleGroup(item->action);
	EngClientCmd("play buttons/button14");
	return true;
}

void ClientPerfMenuPaint(MenuPagePaint& ui) {
	if (g_menuPage != kMenuPageClientPerf) return;
	wchar_t buf[192]{};
	swprintf_s(buf, 192, UiText(UiId::ClientPerfTitle, L"客户端性能预设  v%s"), SKEETO_VERSION_W);
	ui.Line(10, ui.cTitle, buf);
	ui.Rule();
	int y = 48;
	const int lh = MenuDesignLineH();
	y = SurfWrapDesign(y, ui.cHint,
	    UiText(UiId::ClientPerfHint,
	        L"    按组写入 ConVar；关闭还原本组。不含加载提速已管的 mod_load_*。收益因机而异，默认关。"),
	    MenuHintGap());
	const bool host = ListenDetectHost();
	for (int digit = 1; digit <= kMenuItemsPerPage; ++digit) {
		const ClientPerfMenuItem* item = MenuRowAt(kClientPerfMenuItems, g_menuSub, digit);
		if (!item) break;
		const bool locked = item->action == kClientPerfListenNet && !host;
		const bool on = g_optClientPerf[item->action];
		swprintf_s(buf, 192, UiText(item->id, item->text), MenuOnOff(on));
		MenuRenumberItem(buf, _countof(buf), digit);
		ui.Line(y, locked ? ui.cMuted : MenuToggleStyle(on), buf);
		y += lh;
		const wchar_t* detail = locked
			? UiText(UiId::ClientPerfListenNetLocked, L"    仅听服主机可用；当前非主机已锁定。")
			: UiText(item->detailId, item->detail);
		y = SurfWrapDesign(y, locked ? ui.cMuted : ui.cHint, detail, MenuHintGap());
	}
	ui.Footer();
}
