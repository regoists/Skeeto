#pragma once
// Hide-back (client addon model) detour: hook state, filter and pump.
// client_hide_back_* settings live in settings/skeeto_clientux_settings.*.
#include <cstdint>

struct BackItemsStatus {
	bool hooked, failed;
	uint32_t calls, filtered, wrongThread; // process totals
};
BackItemsStatus ClientUxBackItemsStatus();
// Game-thread hook lifecycle; the off path is O(1).
void ClientUxBackItemsPump();
