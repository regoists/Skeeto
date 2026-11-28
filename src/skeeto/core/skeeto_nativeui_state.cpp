#include "skeeto_nativeui_settings.h"

SRWLOCK g_nativeUiConfigLock = SRWLOCK_INIT;
sknativeui::Config g_nativeUiConfig[2] = { sknativeui::Defaults(0), sknativeui::Defaults(1) };
std::atomic_uint g_nativeUiRevision[2]{ {1}, {1} };
std::atomic_uint g_nativeUiWanted{ 0 };
std::atomic_int g_nativeUiStatus[2]{};
std::atomic_uint g_nativeUiBindings[2]{};
