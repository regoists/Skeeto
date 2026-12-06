#include "bus/commands/skeeto_skcmd_menu_bus_externs.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include <Windows.h>
#include <atomic>

void SkCmd_SkeetoMenu(int*) {
	// A real command callback wins over the deferred bracket fallback, avoiding
	// a second toggle on the following Paint.
	g_menuBracketPendingAt.store(0, std::memory_order_release);
	if (GetTickCount() < g_menuIgnoreOpenUntil) return;
	g_menuCmdStamp = GetTickCount();
	MenuToggle();
}

// Bindable direct command: opens the CF crosshair page; pressing it again while
// already on that page closes it.
void SkCmd_CfXhairPage(int*) {
	g_menuBracketPendingAt.store(0, std::memory_order_release);
	g_menuCmdStamp = GetTickCount();
	MenuOpenPage(kMenuPageCfCrosshair);
}
