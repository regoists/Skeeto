#pragma once

// Publish the current settings on the game thread. An enclosing menu action coalesces requests.
void SaveSettings();

#include <cstdint>

// Absolute GetTickCount deadline; the latest request replaces any earlier one.
// Scheduling never writes the file. Existing Paint pumps consume a due request
// and publish its complete snapshot on the owner thread.
void RequestDeferredSettingsSave(std::uint32_t deadline);
bool ConsumeDeferredSettingsSaveIfDue();
bool DeferredSettingsSavePending();
// An accepted snapshot already holds the pending edit. A retry uses those same owned bytes.
void CancelDeferredSettingsSave();

// One logical action persists at most once. While a hold is open on this thread,
// SaveSettings() only records the request and the outermost owner writes afterwards.
void BeginSettingsSaveHold();
bool HoldSettingsSave();     // true: recorded, the caller must not write now
bool EndSettingsSaveHold();  // true: the outermost hold closed with a recorded request
