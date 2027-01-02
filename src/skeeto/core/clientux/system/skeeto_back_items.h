#pragma once
// Hide-back (client addon model) detour: hook state, filter and pump.
#include <cstdint>

enum class ClientBackItemCategory : unsigned char {
	Medicine, Medical, Throwables, Tongue, Count
};

// Startup binds the INI fields. Interactive changes run on the game thread.
extern bool g_optClientHideBackItems;
extern bool g_optClientBackItemHidden[(int)ClientBackItemCategory::Count];

struct BackItemsStatus {
	bool hooked, failed, enabled;
	uint32_t calls, filtered, wrongThread; // process totals
};
BackItemsStatus ClientUxBackItemsStatus();
// Game-thread hook lifecycle; the off path is O(1).
void ClientUxBackItemsPump();
