#pragma once
// Offsets / paint-loading state owned by client_runtime.
#include <Windows.h>
#include <atomic>
#include "settings/skeeto_listen_local_settings.h"

extern std::atomic<bool> g_paintLoading;
extern int g_offEffects;
extern int g_offRenderMode;
extern int g_offClrRender;
extern int g_offHealthCommon;
extern int g_offLifeStateCommon;
extern int g_offOriginCommon;
