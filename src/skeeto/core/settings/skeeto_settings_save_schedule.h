#pragma once

#include <cstdint>

// Absolute GetTickCount deadline; the latest request replaces any earlier one.
// Scheduling never writes the file. Existing Paint pumps consume a due request
// before attempting the synchronous save.
void RequestDeferredSettingsSave(std::uint32_t deadline);
bool ConsumeDeferredSettingsSaveIfDue();
bool DeferredSettingsSavePending();
// A completed full write already holds the pending edit, so the later rewrite is dropped.
void CancelDeferredSettingsSave();

// One logical action persists at most once. While a hold is open on this thread,
// SaveSettings() only records the request and the outermost owner writes afterwards.
void BeginSettingsSaveHold();
bool HoldSettingsSave();     // true: recorded, the caller must not write now
bool EndSettingsSaveHold();  // true: the outermost hold closed with a recorded request
