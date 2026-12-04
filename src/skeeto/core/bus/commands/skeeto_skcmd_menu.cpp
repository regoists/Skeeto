#include "bus/commands/skeeto_skcmd_menu_bus_externs.h"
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
