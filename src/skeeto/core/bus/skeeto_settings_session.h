#pragma once

#include <cstddef>

// Startup owns the initial read and any synchronous migration. Keep the
// worker's path local to its lifetime, including the last shutdown drain.
void SettingsFilePath(char* out, std::size_t n);
void LoadSettings();

// Paint consumes a due request without performing file I/O.
void PumpDeferredSettings();
