#pragma once
// Main-menu background bridge. Settings live in settings/skeeto_background_settings;
// decode and playback live in platform/skeeto_background.
#include <Windows.h>
#include <atomic>
#include <cstdint>

extern std::atomic_bool g_backgroundCoreInitialized;
extern std::atomic_bool g_backgroundShutdownPending;
extern std::atomic_int g_backgroundPauseRequest; // console -> Paint: 0 resume, 1 pause, 2 toggle
extern void* g_backgroundVolumeVar;
extern bool g_backgroundWasMenuActive;
extern bool g_backgroundGameUiHooked;
extern bool g_backgroundUsingBik;
extern int g_backgroundLastBackend; // 0 none, 1 Source Surface, 3 native BIK

void BackgroundApplyConfig();
void BackgroundSyncVolumeFromConVar();
void BackgroundLifecyclePump(); // Worker only: decoder teardown may wait.
void BackgroundPaintBeforeOriginal(int mode);
void BackgroundPaintAfterOriginal();
void BackgroundResetHoldBudget();
void RegisterSkeetoBackgroundVolumeConVar();
const wchar_t* BackgroundFitNameW(int fit);
void BackgroundCurrentNameW(wchar_t* out, int cap);

// GameUI/engine probes shared with the homepage, ESC menu and catalog precache.
bool BackgroundConsoleOpen();
bool BackgroundPtrInModule(const void* p, HMODULE mod);
bool BackgroundIsGameUiPaintHook(const void* address);
bool BackgroundInstallGameUiHook();
void BackgroundRemoveGameUiHook();
bool BackgroundLocateGameUiPaint(HMODULE mod, void*** outSlot, uintptr_t* outPaint);
