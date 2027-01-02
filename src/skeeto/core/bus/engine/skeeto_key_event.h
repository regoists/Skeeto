#pragma once

#include <atomic>

// Level-hook bootstrap publishes VClient016. Only Paint installs IN_KeyEvent.
extern std::atomic<void*> g_baseClient;
void InstallClientKeyEventOnce();
