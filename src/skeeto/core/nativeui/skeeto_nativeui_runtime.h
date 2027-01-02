#pragma once
#include <Windows.h>
#include <atomic>

// The settings owner publishes the two-bit activation mask for Paint and startup.
extern std::atomic_uint g_nativeUiWanted;

// Paint publishes diagnostics for each target as a single value. The numeric
// codes are also part of the chat_ui and console_ui status commands.
enum class NativeUiStatus : unsigned short { Off, Waiting, Active, Unsupported, Fault };
struct NativeUiReport {
	NativeUiStatus status;
	unsigned short bindings;
};
static_assert(std::atomic<NativeUiReport>::is_always_lock_free);
extern std::atomic<NativeUiReport> g_nativeUiReport[2];

// Paint owns native panel and font state. The host owns the map-entry timestamp.
void NativeUiPaintPump(int mode, const std::atomic<DWORD>& mapEntryAt);
